#pragma once
#include "AssetBehaviors.h"

#include "ClipAsset.h"
#include "Entity.h"
#include "EditorAssetEntries.h"
#include "EditorAssetDatabase.h"
#include "EditorState.h"
#include "AnimationStateMachineEditorWindow.h"
#include "PrefabEditorWindow.h"
#include "ClipAssetEditorWindow.h"
#include "Iscene.h"
#include "EditorSceneActions.h"

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <system_error>
#include <utility>

namespace buki
{
	void AssetBehaviorBase::OnReferenceChanged(EditorAssetDatabase& database, const std::string& ownerAssetPath, const std::string& oldReferencedPath, const std::string& newReferencedPath)
	{

		database.UpdateReference(
			ownerAssetPath,
			oldReferencedPath,
			newReferencedPath);

	}

	bool AssetBehaviorBase::UpdateReferences(EditorAssetDatabase& database, const std::string& referencingAssetPath, const std::string& oldReferencedPath, const std::string& newReferencedPath)
	{
		// Most asset types do not reference other assets yet.
		return true;
	}

	bool ClipAssetBehavior::Create(
		const std::string& directory,
		const std::string& baseName,
		std::string& outPath)
	{
		const std::string name = baseName.empty()
			? "NewClip"
			: baseName;

		std::string path =
			directory + "/" + name + ".clip";

		int suffix = 1;

		while (std::ifstream(path).good())
		{
			path = directory + "/" + name +
				std::to_string(suffix++) + ".clip";
		}

		ClipAsset clip;
		clip.name = name;
		clip.path = path;
		clip.loop = true;

		SpriteFrame frame;
		frame.texturePath = "";
		frame.duration = 0.1f;

		clip.frames.push_back(frame);

		if (!clip.SaveToFile(path))
			return false;

		outPath = path;
		return true;
	}

	void ClipAssetBehavior::OnDoubleClick(
		EditorState& state,
		const BrowserEntry& entry)
	{
		state.assetEditorWindows.OpenAssetWindow<ClipAssetEditorWindow>(
			entry.path,
			state,
			entry.path);
	}

	void ClipAssetBehavior::OnDropped(
		EditorState& state,
		const std::string& assetPath,
		const std::string& targetPath)
	{
		// Clips are not instantiated into scenes,
		// so this can remain empty for now.
	}

	bool ClipAssetBehavior::UpdateReferences(
		EditorAssetDatabase& database,
		const std::string& referencingAssetPath,
		const std::string& oldReferencedPath,
		const std::string& newReferencedPath)
	{
		return true;
	}

	void ClipAssetBehavior::CollectReferences(EditorAssetDatabase& database, const std::string& path, std::vector<std::string>& outReferences)
	{
	}

	bool AnimationAssetBehavior::Create(
		const std::string& directory,
		const std::string& baseName,
		std::string& outPath)
	{
		const std::string name = baseName.empty()
			? "NewAnimation"
			: baseName;

		std::string path =
			directory + "/" + name + ".anim";

		int suffix = 1;

		while (std::ifstream(path).good())
		{
			path = directory + "/" + name +
				std::to_string(suffix++) + ".anim";
		}

		AnimationAsset asset;
		asset.name = name;
		asset.path = path;
		asset.initialState = "Idle";

		AnimationState idleState;
		idleState.id = GenerateEditorId();
		idleState.name = "Idle";
		idleState.clipPath = "";

		asset.states.push_back(idleState);

		if (!asset.SaveToFile(path))
			return false;

		outPath = path;
		return true;
	}

	void AnimationAssetBehavior::OnDoubleClick(
		EditorState& state,
		const BrowserEntry& entry)
	{
		state.assetEditorWindows.OpenAssetWindow<
			AnimationStateMachineEditorWindow>(
				entry.path,
				state,
				entry.path);
	}

	void AnimationAssetBehavior::OnDropped(
		EditorState& state,
		const std::string& assetPath,
		const std::string& targetPath)
	{
		// Animations are not dropped into scenes yet.
	}

	bool AnimationAssetBehavior::UpdateReferences(
		EditorAssetDatabase& database,
		const std::string& referencingAssetPath,
		const std::string& oldReferencedPath,
		const std::string& newReferencedPath)
	{
		AnimationAsset asset;

		if (!asset.LoadFromFile(referencingAssetPath))
			return false;

		bool changed = false;

		for (AnimationState& state : asset.states)
		{
			if (state.clipPath == oldReferencedPath)
			{
				state.clipPath = newReferencedPath;
				changed = true;
			}
		}

		if (!changed)
			return true;

		if (!asset.SaveToFile(referencingAssetPath))
			return false;

		database.AddLastChangedReferencingAsset(
			referencingAssetPath);

		return true;
	}

	void AnimationAssetBehavior::CollectReferences(
		EditorAssetDatabase& database,
		const std::string& path,
		std::vector<std::string>& outReferences)
	{
		AnimationAsset asset;

		if (!asset.LoadFromFile(path))
			return;

		for (const AnimationState& state : asset.states)
		{
			if (state.clipPath.empty())
				continue;

			outReferences.push_back(state.clipPath);
		}
	}

	bool PrefabAssetBehavior::Create(
		const std::string& directory,
		const std::string& baseName,
		std::string& outPath)
	{
		// Implement when you add prefab creation to the browser.
		return false;
	}

	void buki::PrefabAssetBehavior::OnDoubleClick(EditorState& state, const BrowserEntry& entry)
	{
		state.assetEditorWindows.OpenAssetWindow<
			PrefabEditorWindow>(
				entry.path,
				state,
				entry.path);
	}

	void PrefabAssetBehavior::OnDropped(
		EditorState& state,
		const std::string& assetPath,
		const std::string& targetPath)
	{
		auto* world = Engine::Get().GetWorldPtr();

		if (world)
		{
			world->InstantiatePrefab(assetPath);
		}
	}

	bool PrefabAssetBehavior::UpdateReferences(EditorAssetDatabase& database, const std::string& referencingAssetPath, const std::string& oldReferencedPath, const std::string& newReferencedPath)
	{
		// Add this when prefabs can reference other prefabs/assets.
		return true;
	}
	void PrefabAssetBehavior::CollectReferences(EditorAssetDatabase& database, const std::string& path, std::vector<std::string>& outReferences)
	{
	}

	static void OpenSceneNow(EditorState& state, const BrowserEntry& entry)
	{
		auto* world = Engine::Get().GetWorldPtr();

		if (!world)
		{
			return;
		}

		const std::string scenePath = ToAssetRelativePath(entry.path);

		if (scenePath.empty())
		{
			return;
		}

		// Save the outgoing scene's editor camera settings.
		if (!state.scenePreviewSession.path.empty())
		{
			state.scenePreviewSession.cameraSettings.Serialize(
				state.scenePreviewSession.path);
		}

		// LoadScene() can destroy the current world before returning false.
		state.selectedEntity = nullptr;
		state.activeEntity = nullptr;
		state.selectedEntities.clear();

		state.selectedComponent = nullptr;
		state.activeComponent = nullptr;
		state.selectedComponents.clear();

		state.selectedPrefabEntity = nullptr;
		state.selectedPrefabPath.clear();

		state.selectedScenePath.clear();
		state.scenePreviewSession.path.clear();
		state.scenePreviewSession.prefabEntities.clear();

		if (!world->LoadScene(scenePath))
		{
			state.ClearSceneDirty();

			Engine::Get().Log().LogError("Failed to load scene: " + scenePath);

			return;
		}

		state.selectedScenePath = scenePath;
		state.scenePreviewSession.path = scenePath;

		auto& settings =
			state.scenePreviewSession.cameraSettings;

		settings = CameraSettings{};

		// Start with the camera loaded from the scene file.
		if (Camera2D* camera =
			Engine::Get().GetActiveCameraPtr())
		{
			settings.position =
			{
				camera->position.x,
				camera->position.y
			};

			settings.zoom = camera->zoom;

			// Saved editor settings override the scene-file defaults.
			settings.Deserialize(scenePath);

			camera->position =
			{
				settings.position.x,
				settings.position.y
			};

			camera->zoom = settings.zoom;
		}

		state.viewportDisplayMode = settings.displayMode;

		state.scenePreviewSession.open = true;
		state.scenePreviewSession.focused = false;
		state.scenePreviewSession.hovered = false;

		state.showSceneView = true;
		state.requestSceneWindowFocus = true;

		state.ClearSceneDirty();
	}

	bool SaveCurrentEditorScene(EditorState& state)
	{
		auto* world = Engine::Get().GetWorldPtr();

		if (world == nullptr ||
			world->GetCurrentScenePath().empty())
		{
			Engine::Get().Log().LogWarning(
				"There is no current scene to save.");
			return false;
		}

		if (!world->SaveCurrentScene())
		{
			Engine::Get().Log().LogError(
				"Failed to save the current scene.");
			return false;
		}

		state.ClearSceneDirty();
		return true;
	}

	void RequestOpenScene(
		EditorState& state,
		const std::string& path)
	{
		const std::string targetPath =
			ToAssetRelativePath(path);

		if (targetPath.empty())
		{
			return;
		}

		EditorActionQueue::Action action;

		action.documentName = "Current scene";

		action.isModified = [&state]()
			{
				return state.IsSceneDirty();
			};

		action.save = [&state]()
			{
				return SaveCurrentEditorScene(state);
			};

		action.execute = [&state, targetPath]()
			{
				std::error_code error;

				const bool exists = std::filesystem::is_regular_file(
					ToAbsolutePath(targetPath),
					error);

				if (error || !exists)
				{
					Engine::Get().Log().LogError(
						"Cannot open scene: " + targetPath);
					return;
				}

				BrowserEntry entry;
				entry.path = targetPath;
				entry.displayName =
					std::filesystem::path(targetPath).filename().string();
				entry.type = BrowserVisualType::Scene;
				entry.payloadType = "SCENE";

				OpenSceneNow(state, entry);
			};

		state.editorActions.Request(std::move(action));
	}

	void RequestRevertScene(EditorState& state)
	{
		auto* world = Engine::Get().GetWorldPtr();

		if (world == nullptr ||
			world->GetCurrentScenePath().empty())
		{
			return;
		}

		// Use the loaded world's path, not Content Browser selection.
		const std::string scenePath =
			ToAssetRelativePath(world->GetCurrentScenePath());

		EditorActionQueue::Action action;

		action.documentName =
			std::filesystem::path(scenePath).filename().string();

		action.alwaysConfirm = true;
		action.allowSave = false;
		action.discardLabel = "Revert to Saved";

		action.execute = [&state, scenePath]()
			{
				std::error_code error;

				const bool exists = std::filesystem::is_regular_file(
					ToAbsolutePath(scenePath),
					error);

				if (error || !exists)
				{
					Engine::Get().Log().LogError(
						"Cannot revert scene: " + scenePath);
					return;
				}

				BrowserEntry entry;
				entry.path = scenePath;
				entry.displayName =
					std::filesystem::path(scenePath).filename().string();
				entry.type = BrowserVisualType::Scene;
				entry.payloadType = "SCENE";

				OpenSceneNow(state, entry);
			};

		state.editorActions.Request(std::move(action));
	}

	bool SceneAssetBehavior::Create(
		const std::string& directory,
		const std::string& baseName,
		std::string& outPath)
	{
		namespace fs = std::filesystem;

		outPath.clear();

		if (directory.empty())
		{
			Engine::Get().Log().LogWarning("Cannot create a scene without a destination directory.");
			return false;
		}

		constexpr const char* sceneExtension = ".scene";

		const std::string name = baseName.empty() ? "New Scene" : baseName;
		const fs::path directoryPath = fs::path(directory).lexically_normal();

		std::error_code error;

		if (!fs::is_directory(directoryPath, error) || error)
		{
			Engine::Get().Log().LogWarning("Scene destination is not a valid directory: " + directory);
			return false;
		}

		fs::path scenePath = directoryPath / (name + sceneExtension);
		int suffix = 1;

		while (true)
		{
			error.clear();

			const bool exists = fs::exists(scenePath, error);

			if (error)
			{
				Engine::Get().Log().LogWarning("Could not check scene destination: " + scenePath.generic_string());
				return false;
			}

			if (!exists)
			{
				break;
			}

			scenePath = directoryPath / (name + " " + std::to_string(suffix++) + sceneExtension);
		}

		const std::string assetRelativePath = ToAssetRelativePath(scenePath.generic_string());

		if (assetRelativePath.empty())
		{
			Engine::Get().Log().LogWarning("Could not resolve the new scene's asset-relative path.");
			return false;
		}

		nlohmann::json document;

		document["sceneName"] = scenePath.stem().string();
		document["scenePath"] = assetRelativePath;

		Camera2D camera{};
		camera.position = { 0.0f, 0.0f };
		camera.zoom = 1.0f;
		camera.viewportWidth = 1280.0f;
		camera.viewportHeight = 720.0f;

		document["camera"] = camera.Serialize();
		document["entities"] = nlohmann::json::object();

		std::ofstream file(scenePath, std::ios::out | std::ios::trunc);

		if (!file.is_open())
		{
			Engine::Get().Log().LogError("Could not create scene: " + scenePath.generic_string());
			return false;
		}

		file << document.dump(4) << '\n';
		file.close();

		if (!file)
		{
			Engine::Get().Log().LogError("Failed to write scene: " + scenePath.generic_string());

			error.clear();
			fs::remove(scenePath, error);

			return false;
		}

		outPath = scenePath.generic_string();
		return true;
	}
	void buki::SceneAssetBehavior::OnDoubleClick(EditorState& state, const BrowserEntry& entry)
	{
		RequestOpenScene(state, entry.path);
	}
	void SceneAssetBehavior::OnDropped(EditorState& state, const std::string& assetPath, const std::string& targetPath)
	{
	}
	bool SceneAssetBehavior::UpdateReferences(EditorAssetDatabase& database, const std::string& referencingAssetPath, const std::string& oldReferencedPath, const std::string& newReferencedPath)
	{
		return false;
	}
	void SceneAssetBehavior::CollectReferences(EditorAssetDatabase& database, const std::string& path, std::vector<std::string>& outReferences)
	{
	}

	
}