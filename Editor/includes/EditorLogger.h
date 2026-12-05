#pragma once

#include "ILogger.h"
#include "EditorConsole.h"

#include <SDL3/SDL_error.h>

namespace buki
{
    class EditorLogger final : public ILogger
    {
    public:
        explicit EditorLogger(EditorConsole& console) : m_Console(console) {}

        void Log(LogLevel level, std::string_view text) override { LogTo("Engine", level, text); }

        void LogTo(std::string_view channel, LogLevel level, std::string_view text) override
        {
            ConsoleLevel consoleLevel = ConsoleLevel::Info;

            switch (level)
            {
            case LogLevel::Success: consoleLevel = ConsoleLevel::Success; break;
            case LogLevel::Warning: consoleLevel = ConsoleLevel::Warning; break;
            case LogLevel::Error: consoleLevel = ConsoleLevel::Error; break;
            case LogLevel::Message:
            default: break;
            }

            m_Console.Add(consoleLevel, std::string(channel), std::string(text));
        }

        void LogMessage(std::string_view text) override { Log(LogLevel::Message, text); }
        void LogSuccess(std::string_view text) override { Log(LogLevel::Success, text); }
        void LogWarning(std::string_view text) override { Log(LogLevel::Warning, text); }
        void LogError(std::string_view text) override { Log(LogLevel::Error, text); }
        void LogSdlError() override { LogError(SDL_GetError()); }

    private:
        EditorConsole& m_Console;
    };
}