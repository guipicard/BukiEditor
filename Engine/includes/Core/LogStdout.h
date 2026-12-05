#pragma once

#include "ILogger.h"

#include <mutex>

namespace buki
{
    // Writes machine-readable lines to the process's stdout pipe: @@buki|<level>|<channel>|<text>
    class LogStdout final : public ILogger
    {
    public:
        void Log(LogLevel level, std::string_view text) override;
        void LogTo(std::string_view channel, LogLevel level, std::string_view text) override;
        void LogMessage(std::string_view text) override;
        void LogSuccess(std::string_view text) override;
        void LogWarning(std::string_view text) override;
        void LogError(std::string_view text) override;
        void LogSdlError() override;

    private:
        std::mutex m_Mutex;
    };
}