#include "LogStdout.h"

#include <SDL3/SDL_error.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <string>

namespace buki
{
    namespace
    {
        char LevelLetter(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Success: return 'S';
            case LogLevel::Warning: return 'W';
            case LogLevel::Error: return 'E';
            case LogLevel::Message:
            default: return 'M';
            }
        }
    }

    void LogStdout::Log(LogLevel level, std::string_view text)
    {
        LogTo("Game", level, text);
    }

    void LogStdout::LogTo(std::string_view channel, LogLevel level, std::string_view text)
    {
        HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

        if (output == nullptr || output == INVALID_HANDLE_VALUE)
        {
            return;
        }

        std::string line = "@@buki|";
        line += LevelLetter(level);
        line += '|';

        for (char c : channel)
        {
            line += c == '|' ? '_' : c;
        }

        line += '|';

        for (char c : text)
        {
            if (c == '\n')
            {
                line += "\\n";
            }
            else if (c != '\r')
            {
                line += c;
            }
        }

        line += '\n';

        std::lock_guard<std::mutex> lock(m_Mutex);

        DWORD written = 0;
        WriteFile(output, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
    }

    void LogStdout::LogMessage(std::string_view text) { Log(LogLevel::Message, text); }
    void LogStdout::LogSuccess(std::string_view text) { Log(LogLevel::Success, text); }
    void LogStdout::LogWarning(std::string_view text) { Log(LogLevel::Warning, text); }
    void LogStdout::LogError(std::string_view text) { Log(LogLevel::Error, text); }
    void LogStdout::LogSdlError() { LogError(SDL_GetError()); }
}