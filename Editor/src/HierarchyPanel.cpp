#include "HierarchyPanel.h"
#include "EditorState.h"
#include "SceneFolderPath.h"
#include "Engine.h"
#include "Entity.h"
#include "IWorld.h"
#include "imgui.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <utility>
#include <nlohmann/json.hpp>

namespace fp = buki::SceneFolderPath;

namespace
{
	bool Contains(const std::vector<buki::Entity*>& list, buki::Entity* entity)
	{
		return std::find(list.begin(), list.end(), entity) != list.end();
	}

	std::string Lower(std::string value)
	{
		for (char& c : value) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return value;
	}

	void SyncSelection(buki::EditorState& state)
	{
		if (!Contains(state.selectedEntities, state.activeEntity))
			state.activeEntity = state.selectedEntities.empty() ? nullptr : state.selectedEntities.back();
		state.selectedEntity = state.activeEntity;
	}

	struct Row
	{
		buki::Entity* entity = nullptr;
		std::string folder;
		int depth = 0;
		ImGuiSelectionUserData token = 0;
	};

	std::vector<buki::Entity*> GetRowEntities(const Row& row, const std::vector<buki::Entity*>& allEntities)
	{
		if (row.entity != nullptr)
		{
			return { row.entity };
		}

		std::vector<buki::Entity*> result;

		for (buki::Entity* entity : allEntities)
		{
			if (entity != nullptr &&
				fp::Within(entity->GetSceneFolder(), row.folder))
			{
				result.push_back(entity);
			}
		}

		return result;
	}

	bool AllFolderEntitiesSelected(const buki::EditorState& state, const std::vector<buki::Entity*>& entities)
	{
		if (entities.empty())
		{
			return false;
		}

		for (buki::Entity* entity : entities)
		{
			if (!state.IsSelected(entity))
			{
				return false;
			}
		}

		return true;
	}

	ImGuiSelectionUserData FolderToken(const std::string& path)
	{
		const auto hash = static_cast<uint64_t>(std::hash<std::string>{}(path));
		return -static_cast<ImGuiSelectionUserData>((hash & 0x3fffffffffffffffULL) + 1);
	}

	void ApplyRequests(buki::EditorState& state, const std::vector<Row>& rows, const std::vector<buki::Entity*>& allEntities, ImGuiMultiSelectIO* io)
	{
		if (io == nullptr)
		{
			return;
		}

		const auto applyRows = [&](int first, int last, bool selected)
			{
				std::vector<buki::Entity*> targets;

				for (int i = first; i <= last; ++i)
				{
					for (buki::Entity* entity : GetRowEntities(rows[i], allEntities))
					{
						if (!Contains(targets, entity))
						{
							targets.push_back(entity);
						}
					}
				}

				for (buki::Entity* entity : targets)
				{
					if (selected)
					{
						state.AddToSelection(entity);
						state.activeEntity = entity;
					}
					else
					{
						state.RemoveFromSelection(entity);
					}
				}
			};

		for (const ImGuiSelectionRequest& request : io->Requests)
		{
			if (request.Type == ImGuiSelectionRequestType_SetAll)
			{
				if (!request.Selected)
				{
					state.ClearSelection();
				}
				else if (!rows.empty())
				{
					applyRows(
						0,
						static_cast<int>(rows.size()) - 1,
						true);
				}
			}
			else if (request.Type == ImGuiSelectionRequestType_SetRange)
			{
				int first = -1;
				int last = -1;

				for (int i = 0; i < static_cast<int>(rows.size()); ++i)
				{
					if (rows[i].token == request.RangeFirstItem)
					{
						first = i;
					}

					if (rows[i].token == request.RangeLastItem)
					{
						last = i;
					}
				}

				if (first < 0 || last < 0)
				{
					continue;
				}

				if (first > last)
				{
					std::swap(first, last);
				}

				applyRows(first, last, request.Selected);
			}
		}

		SyncSelection(state);
	}

	std::string PayloadString(const ImGuiPayload* payload)
	{
		if (payload == nullptr || payload->Data == nullptr || payload->DataSize <= 0) return {};
		std::string text(static_cast<const char*>(payload->Data), static_cast<size_t>(payload->DataSize));
		const size_t end = text.find('\0');
		if (end != std::string::npos) text.resize(end);
		return text;
	}
}

void buki::HierarchyPanel::Render(EditorState& state)
{
	if (!ImGui::Begin("Hierarchy", &state.showHierarchy))
	{
		ImGui::End();
		return;
	}

	IWorld& world = Engine::Get().World();
	const std::vector<Entity*> all = world.GetEntitiesInWorld();
	const auto folders = world.GetSceneFolders();

	state.selectedEntities.erase(std::remove_if(state.selectedEntities.begin(), state.selectedEntities.end(),
		[&](Entity* e) { return e == nullptr || !Contains(all, e); }), state.selectedEntities.end());
	SyncSelection(state);
	if (!state.selectedFolder.empty() && folders.count(state.selectedFolder) == 0)
		state.selectedFolder.clear();
	if (ImGui::GetDragDropPayload() == nullptr) m_DragEntities.clear();

	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##search", "Search entities or folders...", m_Search, sizeof(m_Search));
	ImGui::Text("Entities: %d  |  Folders: %d", static_cast<int>(all.size()), static_cast<int>(folders.size()));

	std::vector<std::function<void()>> commands;

	const auto selectFolder = [&](const std::string& path)
		{
			state.ClearSelection();
			state.selectedPrefabPath.clear();
			state.selectedPrefabEntity = nullptr;
			state.selectedFolder = path;
		};

	const auto openAncestors = [&](std::string path)
		{
			while (!path.empty())
			{
				m_OpenFolders.insert(path);
				path = fp::Parent(path);
			}
		};

	const auto createEntity = [&](const std::string& folder)
		{
			commands.emplace_back([&, folder]
				{
					Entity* entity = world.CreateEntity("New Entity");
					if (entity == nullptr) return;
					const auto& camera = state.scenePreviewSession.cameraSettings;
					entity->Tm().SetPosition({ camera.position.x, camera.position.y });
					world.SetEntitySceneFolder(entity, folder);
					openAncestors(folder);
					state.SelectOnly(entity);
					state.MarkSceneDirty();
				});
		};

	const auto createFolder = [&](const std::string& parent)
		{
			commands.emplace_back([&, parent]
				{
					const std::string path = world.CreateSceneFolder(parent, "New Folder");
					if (path.empty()) return;
					openAncestors(path);
					selectFolder(path);
					m_RenameIsFolder = true;
					m_RenamePath = path;
					m_RenameEntity = nullptr;
					std::snprintf(m_RenameBuffer, sizeof(m_RenameBuffer), "%s", fp::Name(path).c_str());
					m_Error.clear();
					m_RenameRequested = true;
					state.MarkSceneDirty();
				});
		};

	const auto moveEntities = [&](std::vector<Entity*> targets, const std::string& folder)
		{
			commands.emplace_back([&, targets = std::move(targets), folder]
				{
					bool changed = false;
					for (Entity* entity : targets)
						changed |= world.SetEntitySceneFolder(entity, folder);
					if (changed)
					{
						openAncestors(folder);
						state.MarkSceneDirty();
					}
				});
		};

	const auto acceptDrop = [&](const std::string& destination)
		{
			if (!ImGui::BeginDragDropTarget()) return;
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY"))
			{
				if (payload->DataSize == sizeof(Entity*))
				{
					Entity* source = *static_cast<Entity* const*>(payload->Data);
					if (Contains(all, source))
						moveEntities(Contains(m_DragEntities, source) ? m_DragEntities : std::vector<Entity*>{ source }, destination);
				}
			}
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("BUKI_SCENE_FOLDER"))
			{
				const std::string source = PayloadString(payload);
				commands.emplace_back([&, source, destination]
					{
						if (world.MoveSceneFolder(source, destination))
						{
							const std::string path = fp::Join(destination, fp::Name(source));
							openAncestors(path);
							selectFolder(path);
							state.MarkSceneDirty();
						}
						else m_Error = "Folder not moved: same location, name conflict, or invalid destination.";
					});
			}
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PREFAB"))
			{
				const std::string path = PayloadString(payload);
				commands.emplace_back([&, path, destination]
					{
						Entity* entity = world.InstantiatePrefab(path);
						if (entity == nullptr) return;
						world.SetEntitySceneFolder(entity, destination);
						entity->Set();
						state.SelectOnly(entity);
						openAncestors(destination);
						state.MarkSceneDirty();
					});
			}
			ImGui::EndDragDropTarget();
		};

	const auto creationMenu = [&](const std::string& destination)
		{
			if (ImGui::MenuItem("Create Entity")) createEntity(destination);
			if (ImGui::MenuItem("Create Folder")) createFolder(destination);
		};

	const std::string filter = Lower(m_Search);
	const auto folderMatches = [&](const std::string& folder)
		{
			if (filter.empty() || Lower(folder).find(filter) != std::string::npos) return true;
			for (const std::string& other : folders)
				if (fp::Within(other, folder) && Lower(other).find(filter) != std::string::npos) return true;
			for (Entity* e : all)
				if (e != nullptr && fp::Within(e->GetSceneFolder(), folder) &&
					Lower(e->GetName()).find(filter) != std::string::npos) return true;
			return false;
		};

	std::vector<Row> rows;
	std::function<void(const std::string&, int)> buildRows;
	buildRows = [&](const std::string& parent, int depth)
		{
			for (const std::string& folder : folders)
			{
				if (fp::Parent(folder) != parent || !folderMatches(folder)) continue;
				rows.push_back({ nullptr, folder, depth, FolderToken(folder) });
				if (!filter.empty() || m_OpenFolders.count(folder)) buildRows(folder, depth + 1);
			}
			for (Entity* entity : all)
			{
				if (entity == nullptr || entity->GetSceneFolder() != parent) continue;
				if (!filter.empty() && Lower(entity->GetName()).find(filter) == std::string::npos &&
					Lower(parent).find(filter) == std::string::npos) continue;
				rows.push_back({ entity, {}, depth,
					static_cast<ImGuiSelectionUserData>(reinterpret_cast<intptr_t>(entity)) });
			}
		};
	buildRows({}, 0);

	if (!m_Error.empty()) ImGui::TextWrapped("%s", m_Error.c_str());

	ImGui::BeginChild("HierarchyRows", ImVec2(0, 0), false);
	ImGui::Selectable("Scene Root (drop here)", false);
	acceptDrop({});
	if (ImGui::BeginPopupContextItem("RootContext", ImGuiPopupFlags_MouseButtonRight))
	{
		creationMenu({});
		ImGui::EndPopup();
	}
	ImGui::Separator();

	const ImGuiMultiSelectFlags flags = ImGuiMultiSelectFlags_ClearOnClickVoid | ImGuiMultiSelectFlags_BoxSelect1d | ImGuiMultiSelectFlags_SelectOnClick | ImGuiMultiSelectFlags_ScopeWindow;
	const std::vector<Entity*> selectionBefore = state.selectedEntities;

	Entity* const activeBefore = state.activeEntity;
	Entity* const selectedBefore = state.selectedEntity;

	const std::string folderBefore = state.selectedFolder;
	const std::string prefabPathBefore = state.selectedPrefabPath;
	Entity* const prefabEntityBefore = state.selectedPrefabEntity;

	bool folderExpansionChanged = false;

	ImGuiMultiSelectIO* io = ImGui::BeginMultiSelect(flags, static_cast<int>(state.selectedEntities.size()), static_cast<int>(rows.size()));

	ApplyRequests(state, rows, all, io);

	std::string clickedFolder;
	bool folderClicked = false;
	for (const Row& row : rows)
	{
		const float indent = static_cast<float>(row.depth) * ImGui::GetTreeNodeToLabelSpacing();
		if (indent > 0) ImGui::Indent(indent);
		if (row.entity != nullptr) ImGui::PushID(static_cast<void*>(row.entity));
		else ImGui::PushID(row.folder.c_str());
		ImGui::PushID(row.entity != nullptr ? "EntityRow" : "FolderRow");
		ImGui::SetNextItemSelectionUserData(row.token);

		if (row.entity == nullptr)
		{
			ImGui::SetNextItemOpen(!filter.empty() || m_OpenFolders.count(row.folder) != 0, ImGuiCond_Always);
			ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_NoTreePushOnOpen |
				ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick |
				ImGuiTreeNodeFlags_SpanAvailWidth;
			const std::vector<Entity*> folderEntities = GetRowEntities(row, all);

			const bool folderSelected = AllFolderEntitiesSelected(state, folderEntities) || (folderEntities.empty() && state.selectedFolder == row.folder);

			if (folderSelected)
			{
				nodeFlags |= ImGuiTreeNodeFlags_Selected;
			}
			const bool open = ImGui::TreeNodeEx(fp::Name(row.folder).c_str(), nodeFlags);
			const bool toggledOpen = ImGui::IsItemToggledOpen();

			if (toggledOpen)
			{
				folderExpansionChanged = true;
			}
			if (filter.empty())
			{
				if (open) m_OpenFolders.insert(row.folder);
				else m_OpenFolders.erase(row.folder);
			}
			if (ImGui::IsItemClicked(ImGuiMouseButton_Left) &&
				!toggledOpen &&
				!ImGui::GetIO().KeyCtrl &&
				!ImGui::GetIO().KeyShift)
			{
				folderClicked = true;
				clickedFolder = row.folder;
			}
			if (ImGui::BeginDragDropSource())
			{
				ImGui::SetDragDropPayload("BUKI_SCENE_FOLDER", row.folder.c_str(), row.folder.size() + 1);
				ImGui::TextUnformatted(row.folder.c_str());
				ImGui::EndDragDropSource();
			}
			acceptDrop(row.folder);
			if (ImGui::BeginPopupContextItem("FolderContext", ImGuiPopupFlags_MouseButtonRight))
			{
				const std::string path = row.folder;
				commands.emplace_back([&, path] { selectFolder(path); });
				creationMenu(path);
				if (ImGui::MenuItem("Rename Folder..."))
				{
					m_RenameIsFolder = true;
					m_RenamePath = path;
					m_RenameEntity = nullptr;
					std::snprintf(m_RenameBuffer, sizeof(m_RenameBuffer), "%s", fp::Name(path).c_str());
					m_Error.clear();
					m_RenameRequested = true;
				}
				if (ImGui::MenuItem("Select Contents"))
					commands.emplace_back([&, path]
						{
							state.ClearSelection();
							for (Entity* e : all)
								if (e != nullptr && fp::Within(e->GetSceneFolder(), path)) state.AddToSelection(e);
						});
				if (ImGui::MenuItem("Move Folder to Root", nullptr, false, !fp::Parent(path).empty()))
					commands.emplace_back([&, path]
						{
							if (world.MoveSceneFolder(path, {}))
							{
								selectFolder(fp::Name(path));
								openAncestors(fp::Name(path));
								state.MarkSceneDirty();
							}
							else m_Error = "Cannot move folder: a root folder already has that name.";
						});
				ImGui::Separator();
				if (ImGui::MenuItem("Delete Folder Organization (keep entities)"))
					commands.emplace_back([&, path]
						{
							if (world.DeleteSceneFolder(path))
							{
								state.ClearSelection();
								state.MarkSceneDirty();
							}
						});
				ImGui::TextDisabled("Removes this folder and subfolders; keeps all entities.");
				ImGui::EndPopup();
			}
		}
		else
		{
			Entity* entity = row.entity;
			ImGui::Selectable(entity->GetName().empty() ? "Unnamed Entity" : entity->GetName().c_str(), state.IsSelected(entity));
			if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoHoldToOpenOthers))
			{
				m_DragEntities = state.IsSelected(entity) ? state.selectedEntities : std::vector<Entity*>{ entity };
				Entity* payloadEntity = entity;
				ImGui::SetDragDropPayload("ENTITY", &payloadEntity, sizeof(payloadEntity));
				ImGui::Text("Move %d entity/entities", static_cast<int>(m_DragEntities.size()));
				ImGui::EndDragDropSource();
			}
			if (ImGui::BeginPopupContextItem("EntityContext", ImGuiPopupFlags_MouseButtonRight))
			{
				const std::vector<Entity*> targets = state.IsSelected(entity) ? state.selectedEntities : std::vector<Entity*>{ entity };
				if (!state.IsSelected(entity)) commands.emplace_back([&, entity] { state.SelectOnly(entity); });
				creationMenu(entity->GetSceneFolder());
				if (ImGui::MenuItem("Rename Entity..."))
				{
					m_RenameIsFolder = false;
					m_RenameEntity = entity;
					std::snprintf(m_RenameBuffer, sizeof(m_RenameBuffer), "%s", entity->GetName().c_str());
					m_Error.clear();
					m_RenameRequested = true;
				}
				if (ImGui::BeginMenu("Move Selected To"))
				{
					if (ImGui::MenuItem("Scene Root")) moveEntities(targets, {});
					for (const std::string& folder : folders)
						if (ImGui::MenuItem(folder.c_str())) moveEntities(targets, folder);
					ImGui::EndMenu();
				}
				if (ImGui::MenuItem("Save This Entity as Prefab"))
					commands.emplace_back([&, entity]
						{
							std::string name = entity->GetName();
							if (name.empty()) name = "Prefab";
							for (char& c : name)
								if (std::string("/\\:*?\"<>|").find(c) != std::string::npos) c = '_';
							SaveEntityAsPrefab(entity, std::filesystem::path("../Deployment/Prefabs") / (name + ".prefab"));
						});
				ImGui::Separator();
				if (ImGui::MenuItem("Delete Selected Entities"))
					commands.emplace_back([&, targets]
						{
							state.ClearSelection();
							state.selectedComponents.clear();
							state.selectedComponent = nullptr;
							state.activeComponent = nullptr;
							for (Entity* target : targets) world.RemoveFromScene(target);
							state.MarkSceneDirty();
						});
				ImGui::EndPopup();
			}
		}
		ImGui::PopID();
		ImGui::PopID();
		if (indent > 0) ImGui::Unindent(indent);
	}
	
	ImGuiMultiSelectIO* endIO = ImGui::EndMultiSelect();

	if (folderExpansionChanged)
	{
		state.selectedEntities = selectionBefore;
		state.activeEntity = activeBefore;
		state.selectedEntity = selectedBefore;

		state.selectedFolder = folderBefore;
		state.selectedPrefabPath = prefabPathBefore;
		state.selectedPrefabEntity = prefabEntityBefore;
	}
	else
	{
		ApplyRequests(state, rows, all, endIO);

		if (folderClicked)
		{
			state.ClearSelection();
			state.selectedPrefabPath.clear();
			state.selectedPrefabEntity = nullptr;

			for (Entity* entity : all)
			{
				if (entity != nullptr &&
					fp::Within(
						entity->GetSceneFolder(),
						clickedFolder))
				{
					state.AddToSelection(entity);
				}
			}

			if (state.selectedEntities.empty())
			{
				state.selectedFolder = clickedFolder;
			}

			SyncSelection(state);
		}
	}

	if (ImGui::BeginPopupContextWindow("HierarchyEmptyContext",
		ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
	{
		creationMenu({});
		ImGui::EndPopup();
	}
	ImGui::EndChild();

	for (auto& command : commands) command();

	if (m_RenameRequested)
	{
		ImGui::OpenPopup("Rename Hierarchy Item");
		m_RenameRequested = false;
	}
	if (ImGui::BeginPopupModal("Rename Hierarchy Item", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
	{
		if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
		const bool enter = ImGui::InputText("Name", m_RenameBuffer, sizeof(m_RenameBuffer), ImGuiInputTextFlags_EnterReturnsTrue);
		const bool apply = ImGui::Button("Rename") || enter;
		ImGui::SameLine();
		const bool cancel = ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false);
		if (apply)
		{
			bool success = false;
			if (m_RenameIsFolder)
			{
				const std::string name = m_RenameBuffer;
				if (name == fp::Name(m_RenamePath)) success = true;
				else success = world.RenameSceneFolder(m_RenamePath, name);
				if (success)
				{
					const std::string destination = fp::Join(fp::Parent(m_RenamePath), name);
					selectFolder(destination);
					openAncestors(destination);
				}
			}
			else
			{
				const auto& current = world.GetEntitiesInWorld();
				if (Contains(current, m_RenameEntity))
					success = world.RenameEntity(m_RenameEntity, m_RenameBuffer);
			}
			if (success)
			{
				state.MarkSceneDirty();
				m_Error.clear();
				ImGui::CloseCurrentPopup();
			}
			else m_Error = "Invalid name, name already exists, or item no longer exists.";
		}
		if (!m_Error.empty()) ImGui::TextWrapped("%s", m_Error.c_str());
		if (cancel)
		{
			m_Error.clear();
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
	ImGui::End();
}

void buki::HierarchyPanel::SaveEntityAsPrefab(Entity* entity, const std::filesystem::path& path)
{
	if (entity == nullptr) return;
	std::error_code error;
	std::filesystem::create_directories(path.parent_path(), error);
	if (error) return;
	std::ofstream out(path);
	if (out.is_open()) out << entity->Serialize().dump(4);
}
