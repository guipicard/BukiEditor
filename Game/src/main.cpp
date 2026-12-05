#pragma once
#define win32_LEAN_AND_MEAN
#define VC_EXTRALEAN
#include<Windows.h>
#include "Engine.h"
#include "ComponentFactory.h"
#include "GameComponentRegistration.h"
#include "EngineComponentRegistration.h"
#include "GameDebugWindows.h"
#include "ProjectSettings.h"
#include <string>
#include <cstdio>
#include <set>
#include <filesystem>

using namespace buki;

static std::string GetSceneArgument()
{
	for (int i = 1; i + 1 < __argc; ++i)
	{
		if (std::string(__argv[i]) == "--scene")
		{
			return __argv[i + 1];
		}
	}

	return {};
}

void InitGameplay(const std::string& startupScene) {
	buki::ProjectSettings& project = Engine::Get().Project();

	if (project.scenes.empty()) {
		Engine::Get().Log().LogError("ProjectSettings.json has no scenes, using the built-in list.");
		project.scenes = { "SceneTest", "Menu", "Shapes", "Platformer", "AngryBird", "Ag_Lvl_1", "Ag_Lvl_2", "Ag_Lvl_3", "Test" };
		project.startScene = "Menu";
	}

	for (const std::string& sceneName : project.scenes) {
		Engine::Get().World().Register(sceneName);
	}
	for (const std::string& sceneName : project.scenes) {
		if (!buki::ProjectSettings::SceneFileExists(sceneName)) {
			Engine::Get().Log().LogError("Listed scene has no file: " + buki::ProjectSettings::SceneFilePath(sceneName));
		}
	}
	std::string firstScene = project.startScene;

	if (!startupScene.empty()) {
		firstScene = std::filesystem::path(startupScene).stem().string();
		Engine::Get().World().Register(firstScene);
	}

	Engine::Get().Log().LogMessage("Startup scene: " + firstScene);
	Engine::Get().World().SetLoadScene(firstScene);
}

INT WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ PSTR, _In_ INT) {
	buki::RegisterEngineComponents();
	game::RegisterGameComponents();
	buki::ProjectSettings startupSettings;
	startupSettings.Load("ProjectSettings.json");

	if (Engine::Get().Init("Buki Engine", startupSettings.referenceWidth, startupSettings.referenceHeight)) {
		game::RegisterGameDebugWindows();
		InitGameplay(GetSceneArgument());
		Engine::Get().Start();
		buki::ComponentFactory::Destroy();
	}
	return 0;
}
