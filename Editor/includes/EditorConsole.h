#pragma once

#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace buki
{
    enum class ConsoleLevel
    {
        Info,
        Success,
        Warning,
        Error
    };

    struct ConsoleLine
    {
        ConsoleLevel level = ConsoleLevel::Info;
        std::string channel;
        std::string text;
    };

    class EditorConsole
    {
    public:
        EditorConsole();

        void Add(ConsoleLevel level, const std::string& channel, const std::string& text);
        void AddClassified(const std::string& channel, const std::string& text);
        void AddProcessLine(const std::string& defaultChannel, const std::string& line);
        void Clear(const std::string& channel = std::string());
        void FocusChannel(const std::string& channel);
        void Draw(bool* open);
        void RequestFocus() { m_RequestFocus = true; }

    private:
        static ConsoleLevel Classify(const std::string& text);
        static bool ExtractTag(std::string& channel, std::string& text);
        void DrawLines(const std::string& tabName, const std::string& channelFilter);

        mutable std::mutex m_Mutex;
        std::deque<ConsoleLine> m_Lines;
        std::vector<std::string> m_Channels;
        std::string m_PendingFocus;
        std::string m_CurrentTab = "All";
        char m_Filter[128] = "";
        bool m_AutoScroll = true;
        bool m_ShowInfo = true;
        bool m_ShowWarnings = true;
        bool m_ShowErrors = true;
        bool m_RequestFocus = false;

        static constexpr size_t MaxLines = 10000;
    };
}