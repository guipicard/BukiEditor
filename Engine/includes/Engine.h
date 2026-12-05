#pragma once
#include "Platform/IPlatform.h"

#include "Graphics/TextureManager.h"
#include "Graphics/IGraphics.h"
#include "Core/IInput.h"
#include "Core/ILogger.h"
#include "Core/IWorld.h"
#include "Core/IAudio.h"
#include "PhysicsService.h"
#include <cstdint>
#include <string>
#include "Memory.h"
#include "Graphics/Camera2D.h"
#include "Graphics/FontManager.h"
#include "ScriptFunctionRegistry.h"
#include "AssetManager.h"
#include "ProjectSettings.h"

#include "DebugFeatures.h"
#if BUKI_ENABLE_DEBUG_UI
#include "DebugUI.h"
#endif

namespace buki {
    using Uint32 = std::uint32_t;

    class Engine final {
    public:
        Engine() = default;
        ~Engine() = default;

        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;

        Engine(Engine&&) = delete;
        Engine& operator=(Engine&&) = delete;
        static Engine& Get()
        {
            static Engine instance;
            return instance;
        }
        
        bool Init(const std::string& title, int w, int h);
        void Start();

        int GetFps() const { return m_CurrentFPS; }
        int GetPps() const { return m_CurrentPPS; }

        float GetTimeScale() const { return m_TimeScale; }
        void SetTimeScale(float scale);

        IPlatform& Platform() const { return *m_Platform; }
        IGraphics& Graphics() const { return *m_Graphics; }
        IInput& Input() const { return *m_Input; }
        ILogger& Log() const { return *m_Console; }
        IAudio& Audio() const { return *m_Audio; }
        IWorld& World() const { return *m_World; }
        PhysicsService& Physics() const { return *m_Physics; }
        TextureManager& Textures() { return *m_TextureManager; }
        FontManager& Fonts() { return *m_FontManager; }
        Camera2D& GetActiveCamera() { return m_Camera; }
        const Camera2D& GetActiveCamera() const { return m_Camera; }
        Camera2D* GetActiveCameraPtr() { return &m_Camera; }
        AssetManager& Assets() { return *m_AssetManager; }
        ProjectSettings& Project() { return m_ProjectSettings; }

        void SetLogger(Scope<ILogger> logger) { m_Console = std::move(logger); }

        bool HasWorld() const { return m_World != nullptr; }
        IWorld* GetWorldPtr() const { return m_World.get(); }

        bool HasGraphics() const { return m_Graphics != nullptr; }
        bool HasInput() const { return m_Input != nullptr; }
        bool HasPlatform() const { return m_Platform != nullptr; }
        bool HasLogger() const { return m_Console != nullptr; }

#if BUKI_ENABLE_DEBUG_UI
        DebugUI& Debug() { return *m_DebugUI; }
        bool HasDebugUI() const { return m_DebugUI != nullptr; }
#endif

        void Shutdown();
    private:

        void ProcessInput();
        void FixedUpdate(const float dt);
        void Update(float dt);
        void Render(float alpha);
        void ApplyDisplaySettings();
        void EnforceCameraViewport();

        bool m_KeepViewport = false;
        bool m_ExpandViewport = false;
        bool m_IsInit = false;
        static constexpr Uint32 TARGET_FPS = 60;
        static constexpr Uint32 MS_PER_FRAME = 1000 / TARGET_FPS;
        static constexpr Uint32 TARGET_PPS = 60;
        static constexpr Uint32 FIXED_TIMESTEP = 1000 / TARGET_PPS;

        int m_CurrentFPS = 0;
        int m_CurrentPPS = 0;
        float m_TimeScale = 1.0f;

        Scope<ILogger> m_Console;
        Scope<IPlatform> m_Platform;
        Scope<IGraphics> m_Graphics;
        Scope<IInput> m_Input;
        Scope<IWorld> m_World;
        Scope<PhysicsService> m_Physics;
        Scope<IAudio> m_Audio;

        Scope<TextureManager> m_TextureManager;
        Scope<FontManager> m_FontManager;
        Scope<AssetManager> m_AssetManager;

        Camera2D m_Camera;
        ProjectSettings m_ProjectSettings;

#if BUKI_ENABLE_DEBUG_UI
        void InitializeDebugUI();
        void ShutdownDebugUI();
        Scope<DebugUI> m_DebugUI;
#endif
    };
}