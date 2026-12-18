#pragma once
#include "EditorLayer.h"

#include "Engine.h"
#include "Entity.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "EditorAssetEntries.h"
#include "AssetType.h"
#include "AssetBehaviors.h"
#include "AssetEditorWindowManager.h"
#include "IAssetBehavior.h"

#include "EditorViewportFramebuffer.h"
#include "EditorViewportHelpers.h"
#include "glad/glad.h"
#include "EditorSceneActions.h"

#include <cstdio>
#include <filesystem>
#include <algorithm>

buki::EditorLayer::EditorLayer()
{
	state.assetBehaviors.Register(AssetType::Clip, std::make_unique<ClipAssetBehavior>());

	state.assetBehaviors.Register(AssetType::Anim, std::make_unique<AnimationAssetBehavior>());

	state.assetBehaviors.Register(AssetType::Prefab, std::make_unique<PrefabAssetBehavior>());

	state.assetBehaviors.Register(AssetType::Scene, std::make_unique<SceneAssetBehavior>());

	state.assetDatabase.SetBehaviorRegistry(&state.assetBehaviors);
	state.assetDatabase.ScanDirectory("../Deployment");
}

buki::EditorLayer::~EditorLayer()
{
}

namespace
{
	std::filesystem::path GetDeploymentDirectory()
	{
		std::error_code errorCode;
		const std::filesystem::path absolutePath = std::filesystem::absolute("../Deployment", errorCode);
		return std::filesystem::weakly_canonical(absolutePath, errorCode);
	}

	std::filesystem::path ResolveDeploymentPath(const std::string& assetRelativePath)
	{
		return std::filesystem::absolute(std::filesystem::path("../Deployment") / assetRelativePath).lexically_normal();
	}
}

void buki::EditorLayer::StartPlay()
{
	if (playState != PlayState::Idle || state.selectedScenePath.empty())
	{
		return;
	}

	const std::filesystem::path tempScene = std::filesystem::path("Scenes") / ("__play" + state.selectedScenePath.extension().string());

	auto* world = Engine::Get().GetWorldPtr();

	if (world == nullptr || !world->SaveScene(tempScene.string()))
	{
		console.Add(ConsoleLevel::Error, "Editor", "Failed to write the play-mode scene snapshot.");
		return;
	}

	playScenePath = tempScene.string();
	showConsole = true;

	console.RequestFocus();
	console.Clear("Build");
	console.Clear("Game");
	console.FocusChannel("Build");

	if (!buildBeforePlay)
	{
		const std::filesystem::path deploymentExe = GetDeploymentDirectory() / "Game.exe";
		const std::filesystem::path buildExe = GetDeploymentDirectory().parent_path() / "build" / "x64" / "Debug" / "Game.exe";

		std::error_code deployError;
		std::error_code buildError;

		const auto deployTime = std::filesystem::last_write_time(deploymentExe, deployError);
		const auto buildTime = std::filesystem::last_write_time(buildExe, buildError);

		if (!deployError && !buildError && buildTime > deployTime)
		{
			console.Add(ConsoleLevel::Warning, "Editor", "Deployment/Game.exe is older than the last build output. Enable 'Rebuild code' to deploy the new one.");
		}
	}
	if (!buildBeforePlay)
	{
		LaunchGame();
		return;
	}

	const std::filesystem::path root = GetDeploymentDirectory().parent_path();
	const std::filesystem::path script = root / "build-game.bat";

	console.FocusChannel("Build");

	if (!std::filesystem::exists(script))
	{
		console.Add(ConsoleLevel::Error, "Editor", "build-game.bat not found at " + script.string());
		CleanupPlayScene();
		return;
	}

	console.Add(ConsoleLevel::Info, "Build", "Building Game...");

	const std::string command = "cmd.exe /d /c \"\"" + script.string() + "\" --no-pause\"";

	const bool started = buildProcess.Launch(command, root.string(), [this](const std::string& line) { console.AddProcessLine("Build", line); }, true);

	if (!started)
	{
		console.Add(ConsoleLevel::Error, "Editor", buildProcess.LastError());
		CleanupPlayScene();
		return;
	}

	playState = PlayState::Building;
}

void buki::EditorLayer::LaunchGame()
{
	if (playScenePath.empty() || !std::filesystem::exists(ResolveDeploymentPath(playScenePath)))
	{
		console.Add(ConsoleLevel::Error, "Editor", "Play scene snapshot is missing. Not launching.");
		playState = PlayState::Idle;
		return;
	}

	const std::filesystem::path deploymentDirectory = GetDeploymentDirectory();
	const std::filesystem::path executablePath = deploymentDirectory / "Game.exe";

	if (!std::filesystem::exists(executablePath) || !std::filesystem::exists(deploymentDirectory / "SDL3.dll"))
	{
		console.Add(ConsoleLevel::Error, "Editor", "Game.exe or SDL3.dll missing in " + deploymentDirectory.string());
		CleanupPlayScene();
		playState = PlayState::Idle;
		return;
	}

	const std::string command = "\"" + executablePath.string() + "\" --scene \"" + playScenePath + "\" --editor-log";

	console.FocusChannel("Game");
	console.Add(ConsoleLevel::Info, "Editor", "Launching: " + command);

	const bool started = gameProcess.Launch(command, deploymentDirectory.string(), [this](const std::string& line) { console.AddProcessLine("Game", line); });

	if (!started)
	{
		console.Add(ConsoleLevel::Error, "Editor", gameProcess.LastError());
		CleanupPlayScene();
		playState = PlayState::Idle;
		return;
	}

	playState = PlayState::Running;
}

void buki::EditorLayer::UpdatePlay()
{
	if (playState == PlayState::Building)
	{
		buildProcess.Poll();

		if (!buildProcess.IsRunning())
		{
			if (buildProcess.ExitCode() == 0)
			{
				console.Add(ConsoleLevel::Info, "Editor", "Build succeeded.");
				LaunchGame();
			}
			else
			{
				char message[96];
				std::snprintf(message, sizeof(message), "Build failed (exit code %lu). Game not launched.", buildProcess.ExitCode());
				console.Add(ConsoleLevel::Error, "Editor", message);
				CleanupPlayScene();
				playState = PlayState::Idle;
			}
		}
	}
	else if (playState == PlayState::Running)
	{
		gameProcess.Poll();

		if (!gameProcess.IsRunning())
		{
			char message[96];
			std::snprintf(message, sizeof(message), "Game exited with code 0x%08lX", gameProcess.ExitCode());
			console.Add(gameProcess.ExitCode() == 0 ? ConsoleLevel::Info : ConsoleLevel::Error, "Editor", message);
			CleanupPlayScene();
			playState = PlayState::Idle;
		}
	}
}

void buki::EditorLayer::StopPlay()
{
	if (playState == PlayState::Building)
	{
		buildProcess.Stop();
		console.Add(ConsoleLevel::Warning, "Editor", "Build cancelled.");
	}
	else if (playState == PlayState::Running)
	{
		gameProcess.Stop();
		console.Add(ConsoleLevel::Info, "Editor", "Game stopped.");
	}

	CleanupPlayScene();
	playState = PlayState::Idle;
}

void buki::EditorLayer::CleanupPlayScene()
{
	if (!playScenePath.empty())
	{
		std::error_code errorCode;
		std::filesystem::remove(ResolveDeploymentPath(playScenePath), errorCode);
		playScenePath.clear();
	}
}

void buki::EditorLayer::DrawPlayControls()
{
	if (playState == PlayState::Idle)
	{
		ImGui::BeginDisabled(state.selectedScenePath.empty());

		if (ImGui::Button("Play"))
		{
			StartPlay();
		}

		ImGui::EndDisabled();
	}
	else
	{
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.15f, 0.15f, 1.0f));

		if (ImGui::Button(playState == PlayState::Building ? "Cancel" : "Stop"))
		{
			StopPlay();
		}

		ImGui::PopStyleColor();
	}

	ImGui::SameLine();
	ImGui::Checkbox("Rebuild code", &buildBeforePlay);

	if (ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("Run build-game.bat before launching.\nWhen off, the existing Game.exe in Deployment is launched as-is.");
	}

	ImGui::SameLine();
	ImGui::TextUnformatted(playState == PlayState::Building ? "Building..." : playState == PlayState::Running ? "Running" : "Idle");
	ImGui::SameLine();
}

void buki::EditorLayer::DrawProjectSettings()
{
	const char* title = projectSettingsDirty ? "Project Settings *###ProjectSettings" : "Project Settings###ProjectSettings";

	if (!ImGui::Begin(title, &showProjectSettings))
	{
		ImGui::End();
		return;
	}

	ProjectSettings& project = Engine::Get().Project();

	const auto openScene = [this](const std::string& name)
		{
			IAssetBehavior* behavior = state.assetBehaviors.Find(AssetType::Scene);

			if (behavior == nullptr)
			{
				return;
			}

			BrowserEntry entry;
			entry.path = ToAssetRelativePath(std::filesystem::absolute(ProjectSettings::SceneFilePath(name)).lexically_normal());
			entry.displayName = name + ".scene";
			entry.type = BrowserVisualType::Scene;
			entry.payloadType = "SCENE";

			behavior->OnDoubleClick(state, entry);
		};

	ImGui::SeparatorText("Scenes in build");
	ImGui::TextDisabled("Scenes load from Deployment/Scenes. Order matters: LoadNextScene() follows this list.");

	const bool hasSelection = !state.selectedScenePath.empty();
	const std::string selectedName = hasSelection ? state.selectedScenePath.stem().string() : std::string();
	const bool selectedExists = hasSelection && ProjectSettings::IsBuildableScenePath(state.selectedScenePath.generic_string());
	const bool canAddSelected = selectedExists && !project.Contains(selectedName);

	ImGui::BeginDisabled(!canAddSelected);

	if (ImGui::Button("Add selected scene"))
	{
		project.scenes.push_back(selectedName);

		if (project.scenes.size() == 1)
		{
			project.startScene = selectedName;
		}

		projectSettingsDirty = true;
	}

	ImGui::EndDisabled();
	ImGui::SameLine();

	if (ImGui::Button("Add all from folder"))
	{
		for (const std::string& name : ProjectSettings::ScanSceneFolder())
		{
			if (!project.Contains(name))
			{
				project.scenes.push_back(name);
				projectSettingsDirty = true;
			}
		}

		if (!project.Contains(project.startScene) && !project.scenes.empty())
		{
			project.startScene = project.scenes.front();
		}
	}

	ImGui::SameLine();

	if (ImGui::Button("Remove missing"))
	{
		const size_t before = project.scenes.size();

		project.scenes.erase(std::remove_if(project.scenes.begin(), project.scenes.end(), [](const std::string& name) { return !ProjectSettings::SceneFileExists(name); }), project.scenes.end());

		if (project.scenes.size() != before)
		{
			projectSettingsDirty = true;
		}

		if (!project.Contains(project.startScene) && !project.scenes.empty())
		{
			project.startScene = project.scenes.front();
		}
	}

	if (hasSelection && !selectedExists)
	{
		ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "%s is not in Deployment/Scenes, so the Game cannot load it by name.", selectedName.c_str());
	}
	else if (hasSelection)
	{
		ImGui::TextDisabled("Selected: %s", selectedName.c_str());
	}
	else
	{
		ImGui::TextDisabled("Select a scene in the Content Browser to add it.");
	}

	int removeIndex = -1;
	int moveFrom = -1;
	int moveTo = -1;
	const int count = static_cast<int>(project.scenes.size());

	for (int i = 0; i < count; ++i)
	{
		ImGui::PushID(i);

		const std::string& name = project.scenes[i];
		const bool exists = ProjectSettings::SceneFileExists(name);
		const bool isStart = name == project.startScene;

		ImGui::Text("%d", i);
		ImGui::SameLine(40.0f);

		if (!exists)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
		}

		ImGui::TextUnformatted(name.c_str());

		if (!exists)
		{
			ImGui::PopStyleColor();
			ImGui::SameLine(200.0f);
			ImGui::TextDisabled("(file missing)");
		}

		ImGui::SameLine(160.0f);

		ImGui::BeginDisabled(!exists);

		if (ImGui::SmallButton("Open"))
		{
			openScene(name);
		}

		ImGui::EndDisabled();
		ImGui::SameLine();

		if (ImGui::SmallButton("Up") && i > 0)
		{
			moveFrom = i;
			moveTo = i - 1;
		}

		ImGui::SameLine();

		if (ImGui::SmallButton("Down") && i + 1 < count)
		{
			moveFrom = i;
			moveTo = i + 1;
		}

		ImGui::SameLine();

		if (ImGui::SmallButton(isStart ? "Start *" : "Set start"))
		{
			project.startScene = name;
			projectSettingsDirty = true;
		}

		ImGui::SameLine();

		if (ImGui::SmallButton("Remove"))
		{
			removeIndex = i;
		}

		ImGui::PopID();
	}

	ImGui::Button("Drop scene assets here", ImVec2(-FLT_MIN, 32.0f));

	if (ImGui::BeginDragDropTarget())
	{
		if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENE"))
		{
			std::string dropped(static_cast<const char*>(payload->Data), static_cast<size_t>(payload->DataSize));
			dropped.erase(std::find(dropped.begin(), dropped.end(), '\0'), dropped.end());

			const std::string droppedName = std::filesystem::path(dropped).stem().string();

			if (!ProjectSettings::IsBuildableScenePath(dropped))
			{
				console.Add(ConsoleLevel::Warning, "Editor", dropped + " is not in Deployment/Scenes, so the Game cannot load it by name.");
			}
			else if (!project.Contains(droppedName))
			{
				project.scenes.push_back(droppedName);

				if (project.scenes.size() == 1)
				{
					project.startScene = droppedName;
				}

				projectSettingsDirty = true;
			}
		}

		ImGui::EndDragDropTarget();
	}

	if (moveFrom >= 0)
	{
		std::swap(project.scenes[moveFrom], project.scenes[moveTo]);
		projectSettingsDirty = true;
	}

	if (removeIndex >= 0)
	{
		project.scenes.erase(project.scenes.begin() + removeIndex);

		if (!project.Contains(project.startScene) && !project.scenes.empty())
		{
			project.startScene = project.scenes.front();
		}

		projectSettingsDirty = true;
	}

	if (!project.scenes.empty() && !ProjectSettings::SceneFileExists(project.startScene))
	{
		ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "Start scene %s has no file.", project.startScene.c_str());
	}

	ImGui::SeparatorText("Display");

	ImGui::SetNextItemWidth(100.0f);
	projectSettingsDirty |= ImGui::InputInt("Reference width", &project.referenceWidth);

	ImGui::SetNextItemWidth(100.0f);
	projectSettingsDirty |= ImGui::InputInt("Reference height", &project.referenceHeight);

	project.referenceWidth = std::max(project.referenceWidth, 1);
	project.referenceHeight = std::max(project.referenceHeight, 1);

	const char* aspectModes[] = { "keep", "expand" };
	int aspectIndex = project.aspectMode == "expand" ? 1 : 0;

	ImGui::SetNextItemWidth(120.0f);

	if (ImGui::Combo("Aspect mode", &aspectIndex, aspectModes, IM_ARRAYSIZE(aspectModes)))
	{
		project.aspectMode = aspectModes[aspectIndex];
		projectSettingsDirty = true;
	}

	ImGui::Separator();

	if (ImGui::Button("Save"))
	{
		if (project.Save("ProjectSettings.json"))
		{
			projectSettingsDirty = false;
			console.Add(ConsoleLevel::Info, "Editor", "Saved ProjectSettings.json");
		}
		else
		{
			console.Add(ConsoleLevel::Error, "Editor", "Failed to save ProjectSettings.json");
		}
	}

	ImGui::End();
}

void buki::EditorLayer::Render()
{
	UpdatePlay();

	DrawDockspace();

	if (state.showHierarchy)
		hierarchyPanel.Render(state);

	if (state.showInspector)
		inspectorPanel.Render(state);

	if (state.showSceneView)
		sceneViewPanel.Render(state);

	state.assetEditorWindows.DrawWindows();

	RenderSceneViewport();

	if (state.showContentBrowser)
		contentBrowserPanel.Render(state);

	if (showConsole)
		console.Draw(&showConsole);

	if (showProjectSettings)
		DrawProjectSettings();

	if (state.showDemoWindow)
		ImGui::ShowDemoWindow(&state.showDemoWindow);

	state.editorActions.DrawAndProcess();

	state.assetEditorWindows.RemoveClosedWindows();
}

void buki::EditorLayer::RenderSceneViewport()
{
	int renderWidth = static_cast<int>(state.viewportWidth);
	int renderHeight = static_cast<int>(state.viewportHeight);

	if (state.lockViewportRenderSize)
	{
		renderWidth = state.lockedViewportWidth;
		renderHeight = state.lockedViewportHeight;
	}

	if (renderWidth <= 0 || renderHeight <= 0)
	{
		return;
	}


	if (!EditorViewportFramebuffer::Resize(state, renderWidth, renderHeight))
	{
		return;
	}


	GLint previousFramebuffer = 0;
	GLint previousViewport[4] = {};
	GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
	GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
	GLboolean previousDepthMask = GL_TRUE;

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
	glGetIntegerv(GL_VIEWPORT, previousViewport);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

	EditorViewportFramebuffer::Bind(state);

	glViewport(0, 0, state.sceneFramebufferWidth, state.sceneFramebufferHeight);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);

	glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	Camera2D* camera = Engine::Get().GetActiveCameraPtr();

	if (camera)
	{
		const Camera2D previousCamera = *camera;

		const auto& settings = state.scenePreviewSession.cameraSettings;

		camera->position =
		{
			settings.position.x,
			settings.position.y
		};

		camera->zoom = settings.zoom;

		camera->viewportWidth = static_cast<float>(state.sceneFramebufferWidth);

		camera->viewportHeight = static_cast<float>(state.sceneFramebufferHeight);

		Engine::Get().World().Render(1.0f);

		*camera = previousCamera;
	}
	else
	{
		Engine::Get().World().Render(1.0f);
	}

	if (depthTestWasEnabled)
	{
		glEnable(GL_DEPTH_TEST);
	}
	else
	{
		glDisable(GL_DEPTH_TEST);
	}

	glDepthMask(previousDepthMask);

	if (blendWasEnabled)
	{
		glEnable(GL_BLEND);
	}
	else
	{
		glDisable(GL_BLEND);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
	glViewport(previousViewport[0], previousViewport[1], previousViewport[2], previousViewport[3]);
}

void buki::EditorLayer::DrawDockspace()
{
	ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;

	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->WorkPos);
	ImGui::SetNextWindowSize(viewport->WorkSize);
	ImGui::SetNextWindowViewport(viewport->ID);

	window_flags |= ImGuiWindowFlags_NoTitleBar;
	window_flags |= ImGuiWindowFlags_NoCollapse;
	window_flags |= ImGuiWindowFlags_NoResize;
	window_flags |= ImGuiWindowFlags_NoMove;
	window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus;
	window_flags |= ImGuiWindowFlags_NoNavFocus;

	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

	ImGui::Begin("EditorDockspaceRoot", nullptr, window_flags);
	ImGui::PopStyleVar(3);

	DrawMenuBar();

	ImGuiID dockspace_id = ImGui::GetID("EditorDockspace");
	ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

	if (firstLayout)
	{
		BuildDefaultLayout(dockspace_id);
		firstLayout = false;
	}

	ImGui::End();
}

void buki::EditorLayer::BuildDefaultLayout(ImGuiID dockspaceId)
{
	ImGui::DockBuilderRemoveNode(dockspaceId);
	ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(dockspaceId, ImGui::GetMainViewport()->WorkSize);

	ImGuiID dock_main_id = dockspaceId;
	ImGuiID dock_left_id = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Left, 0.22f, nullptr, &dock_main_id);
	ImGuiID dock_right_id = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Right, 0.28f, nullptr, &dock_main_id);
	ImGuiID dock_bottom_id = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Down, 0.25f, nullptr, &dock_main_id);

	state.assetEditorWindows.SetAssetDockNodeId(dock_main_id);

	ImGui::DockBuilderDockWindow("Hierarchy", dock_left_id);
	ImGui::DockBuilderDockWindow("Inspector", dock_right_id);
	ImGui::DockBuilderDockWindow("Scene", dock_main_id);
	ImGui::DockBuilderDockWindow("Content Browser", dock_bottom_id);
	ImGui::DockBuilderDockWindow("Console", dock_bottom_id);

	ImGui::DockBuilderFinish(dockspaceId);
}

void buki::EditorLayer::DrawMenuBar()
{
	if (!ImGui::BeginMenuBar())
	{
		return;
	}

	DrawPlayControls();
	ImGui::Separator();

	if (ImGui::BeginMenu("File"))
	{
		if (ImGui::MenuItem(
			"Open Selected Scene",
			nullptr,
			false,
			!state.selectedScenePath.empty()))
		{
			RequestOpenScene(
				state,
				state.selectedScenePath.generic_string());
		}

		auto* world = Engine::Get().GetWorldPtr();

		const bool hasCurrentScene =
			world != nullptr &&
			!world->GetCurrentScenePath().empty();

		if (ImGui::MenuItem(
			"Save Scene",
			nullptr,
			false,
			hasCurrentScene))
		{
			SaveCurrentEditorScene(state);
		}

		if (ImGui::MenuItem(
			"Revert Scene to Saved...",
			nullptr,
			false,
			hasCurrentScene))
		{
			RequestRevertScene(state);
		}

		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Window"))
	{
		ImGui::MenuItem("Hierarchy", nullptr, &state.showHierarchy);
		ImGui::MenuItem("Inspector", nullptr, &state.showInspector);
		ImGui::MenuItem("Scene", nullptr, &state.showSceneView);
		ImGui::MenuItem("Content Browser", nullptr, &state.showContentBrowser);
		ImGui::MenuItem("ImGui Demo", nullptr, &state.showDemoWindow);
		ImGui::MenuItem("Console", nullptr, &showConsole);
		ImGui::MenuItem("Project Settings", nullptr, &showProjectSettings);
		ImGui::EndMenu();
	}

	ImGui::Separator();

	if (state.selectedScenePath.empty())
	{
		ImGui::TextUnformatted("Scene: <none>");
	}
	else
	{
		ImGui::Text("Scene: %s", state.selectedScenePath.filename().string().c_str());
		if (!Engine::Get().Project().Contains(state.selectedScenePath.stem().string()))
		{
			ImGui::SameLine();
			ImGui::TextDisabled("(not in build)");
		}
	}

	ImGui::Separator();
	ImGui::TextUnformatted(state.IsSceneDirty() ? "Modified" : "Saved");

	ImGui::EndMenuBar();
}
