#include "Engine.h"

#include "LogConsole.h"
#include "LogFile.h"
#include "Platform/SDLPlatform.h"
#include "Graphics/OpenGLGraphics.h"
#include "SDLInput.h"
#include "WorldService.h"
#include "SDL_Audio.h"
#include "PhysicsService.h"
#include "CameraComponent.h"
#include "LogStdout.h"

#include <cstdlib>
#include <cstring>

using namespace buki;

namespace
{
	bool HasLaunchArgument(const char* name)
	{
		for (int i = 1; i < __argc; ++i)
		{
			if (std::strcmp(__argv[i], name) == 0)
			{
				return true;
			}
		}

		return false;
	}
}

bool Engine::Init(const std::string& title, int w, int h)
{
	if (m_Console == nullptr)
	{
		if (HasLaunchArgument("--editor-log"))
		{
			m_Console = MakeScope<LogStdout>();
		}
		else
		{
#if _DEBUG
			m_Console = MakeScope<LogConsole>();
#else
			m_Console = MakeScope<LogFile>("./assets/LogFile.txt");
#endif
		}
	}

	m_Console->LogSuccess("Logger initialized");

	m_Platform = MakeScope<SDLPlatform>();
	if (!m_Platform->Initialize(PlatformWindowDesc{ title, w, h }))
	{
		m_Console->LogSdlError();
		return false;
	}
	m_Console->LogSuccess("Platform initialized");

	m_Graphics = MakeScope<OpenGLGraphics>();
	if (!m_Graphics->Initialize(*m_Platform))
	{
		m_Console->LogError("Graphics initialization failed");
		return false;
	}
	m_Console->LogSuccess("Graphics initialized");

	m_Camera = Camera2D();
	m_Camera.viewportWidth = static_cast<float>(w);
	m_Camera.viewportHeight = static_cast<float>(h);

	m_TextureManager = MakeScope<TextureManager>(*m_Graphics);
	m_FontManager = MakeScope<FontManager>(*m_Graphics);

	m_Input = MakeScope<SDLInput>();
	m_Platform->SetInput(m_Input.get());
	m_World = MakeScope<WorldService>();
	m_Audio = MakeScope<SDL_Audio>();
	m_Physics = MakeScope<PhysicsService>();
#if BUKI_ENABLE_DEBUG_UI
	m_DebugUI = MakeScope<DebugUI>();
#endif
	m_AssetManager = MakeScope<AssetManager>();
	m_AssetManager->SetRoot("../Deployment");
	m_ProjectSettings.Load("ProjectSettings.json");
	m_Physics->InitPhysics();

	m_IsInit = true;
	return true;
}

#if BUKI_ENABLE_DEBUG_UI
void Engine::InitializeDebugUI()
{
	SDLPlatform* platform = dynamic_cast<SDLPlatform*>(m_Platform.get());

	if (platform == nullptr || m_DebugUI == nullptr)
	{
		return;
	}

	if (!m_DebugUI->Initialize(platform->GetWindow(), platform->GetGLContext()))
	{
		m_Console->LogError("Debug UI initialization failed");
		return;
	}

	DebugUI* debugUI = m_DebugUI.get();
	platform->SetEventObserver([debugUI](const void* event) { debugUI->ProcessEvent(event); });
}

void Engine::ShutdownDebugUI()
{
	if (SDLPlatform* platform = dynamic_cast<SDLPlatform*>(m_Platform.get()))
	{
		platform->SetEventObserver(nullptr);
	}

	if (m_DebugUI != nullptr)
	{
		m_DebugUI->Shutdown();
		m_DebugUI.reset();
	}
}
#endif

void Engine::Start()
{
	if (!m_IsInit)
	{
		if (!Init("Buki Engine", 1920, 1080))
		{
			return;
		}
	}

#if BUKI_ENABLE_DEBUG_UI
	InitializeDebugUI();
#endif
	ApplyDisplaySettings();

	m_Console->LogSuccess("Buki initialized");

	Uint64 lastTime = SDL_GetTicks();
	Uint64 accumulator = 0;
	Uint64 fixedAccumulator = 0;

	Uint32 frameCount = 0;
	Uint32 physicsCount = 0;
	Uint64 fpsLastTime = lastTime;

	while (Platform().IsRunning())
	{
		const Uint64 currentTime = SDL_GetTicks();
		const Uint64 elapsed = currentTime - lastTime;
		lastTime = currentTime;

		accumulator += elapsed;
		fixedAccumulator += elapsed;

		ProcessInput();

#if BUKI_ENABLE_DEBUG_UI
		if (m_DebugUI != nullptr)
		{
			m_DebugUI->BeginFrame();
		}
#endif

		bool consumedTransientInputs = false;

		while (accumulator >= MS_PER_FRAME)
		{
			Update(static_cast<float>(MS_PER_FRAME) * 0.001f * m_TimeScale);

			if (!consumedTransientInputs)
			{
				Input().ConsumeTransientInputs();
				consumedTransientInputs = true;
			}

			accumulator -= MS_PER_FRAME;
		}

		while (fixedAccumulator >= FIXED_TIMESTEP)
		{
			FixedUpdate(static_cast<float>(FIXED_TIMESTEP) * 0.001f * m_TimeScale);
			fixedAccumulator -= FIXED_TIMESTEP;
			++physicsCount;
		}

		const float alpha = static_cast<float>(accumulator) / static_cast<float>(MS_PER_FRAME);
		Render(alpha);

		++frameCount;

		if (currentTime - fpsLastTime >= 1000)
		{
			m_CurrentFPS = static_cast<int>(frameCount);
			m_CurrentPPS = static_cast<int>(physicsCount);
			frameCount = 0;
			physicsCount = 0;
			fpsLastTime = currentTime;
		}

		const Uint64 frameTime = SDL_GetTicks() - currentTime;

		if (frameTime < MS_PER_FRAME)
		{
			SDL_Delay(static_cast<Uint32>(MS_PER_FRAME - frameTime));
		}
	}

	Shutdown();
}

void Engine::Render(float alpha)
{
	EnforceCameraViewport();
	CameraComponent::ApplyActiveCamera(m_Camera);

	m_Graphics->BeginFrame();
	m_World->Render(alpha);
	m_Graphics->PresentScene();

#if BUKI_ENABLE_DEBUG_UI
	if (m_DebugUI != nullptr)
	{
		m_DebugUI->Render();
	}
#endif

	m_Graphics->EndFrame();
}

void Engine::ApplyDisplaySettings()
{
	const ProjectSettings& project = m_ProjectSettings;

	if (project.aspectMode == "expand")
	{
		m_ExpandViewport = true;
		m_KeepViewport = false;
		return;
	}

	m_ExpandViewport = false;
	m_KeepViewport = true;

	m_Graphics->SetLogicalResolution(project.referenceWidth, project.referenceHeight, true);
	EnforceCameraViewport();
}

void Engine::EnforceCameraViewport()
{
	if (m_ExpandViewport)
	{
		m_Camera.viewportWidth = static_cast<float>(Platform().GetDrawableWidth());
		m_Camera.viewportHeight = static_cast<float>(Platform().GetDrawableHeight());
	}
	else if (m_KeepViewport)
	{
		m_Camera.viewportWidth = static_cast<float>(m_ProjectSettings.referenceWidth);
		m_Camera.viewportHeight = static_cast<float>(m_ProjectSettings.referenceHeight);
	}
}

void Engine::SetTimeScale(float scale)
{
	m_TimeScale = scale;
}

void Engine::ProcessInput()
{
	Input().BeginFrame();
	Platform().PumpEvents();
	Input().EndFrame();

	if (m_Graphics != nullptr)
	{
		m_Graphics->Resize(Platform().GetDrawableWidth(), Platform().GetDrawableHeight());
	}

	EnforceCameraViewport();
}

void Engine::FixedUpdate(const float dt)
{
	if (m_World != nullptr)
	{
		m_World->FixedUpdate(dt);
	}
}

void Engine::Update(float dt)
{
	if (m_World != nullptr)
	{
		m_World->Update(dt);
	}
}



void Engine::Shutdown()
{
#if BUKI_ENABLE_DEBUG_UI
	ShutdownDebugUI();
#endif

	m_Audio->Destroy();
	m_Audio.reset();

	m_TextureManager->Clear();
	m_TextureManager.reset();

	m_FontManager->Clear();
	m_FontManager.reset();

	m_AssetManager->Clear();
	m_AssetManager.reset();

	m_World->Destroy();
	m_World.reset();

	m_Physics->Destroy();
	m_Physics.reset();


	m_Graphics->Shutdown();
	m_Graphics.reset();

	m_Console.reset();

	m_Input.reset();

	m_Platform->Shutdown();
	m_Platform.reset();


	m_IsInit = false;
}
