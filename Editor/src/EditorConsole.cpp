#include "EditorConsole.h"

#include "imgui.h"
#include "imgui_internal.h"

#include <algorithm>
#include <cctype>
#include <unordered_map>

namespace buki
{
    namespace
    {
        std::string ToLower(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }
    }

    EditorConsole::EditorConsole()
    {
        m_Channels = { "Editor", "Engine", "Build", "Game" };
    }

    void EditorConsole::Add(ConsoleLevel level, const std::string& channel, const std::string& text)
    {
        std::string resolvedChannel = channel;
        std::string resolvedText = text;
        ExtractTag(resolvedChannel, resolvedText);

        std::lock_guard<std::mutex> lock(m_Mutex);

        if (std::find(m_Channels.begin(), m_Channels.end(), resolvedChannel) == m_Channels.end())
        {
            m_Channels.push_back(resolvedChannel);
        }

        m_Lines.push_back({ level, resolvedChannel, resolvedText });

        while (m_Lines.size() > MaxLines)
        {
            m_Lines.pop_front();
        }
    }

    void EditorConsole::AddClassified(const std::string& channel, const std::string& text)
    {
        Add(Classify(text), channel, text);
    }

    void EditorConsole::AddProcessLine(const std::string& defaultChannel, const std::string& line)
    {
        static const std::string marker = "@@buki|";

        if (line.rfind(marker, 0) == 0)
        {
            const size_t levelEnd = line.find('|', marker.size());
            const size_t channelEnd = levelEnd == std::string::npos ? std::string::npos : line.find('|', levelEnd + 1);

            if (levelEnd == marker.size() + 1 && channelEnd != std::string::npos)
            {
                ConsoleLevel level = ConsoleLevel::Info;

                switch (line[marker.size()])
                {
                case 'S': level = ConsoleLevel::Success; break;
                case 'W': level = ConsoleLevel::Warning; break;
                case 'E': level = ConsoleLevel::Error; break;
                default: break;
                }

                const std::string channel = line.substr(levelEnd + 1, channelEnd - levelEnd - 1);
                std::string text = line.substr(channelEnd + 1);

                size_t position = 0;

                while ((position = text.find("\\n", position)) != std::string::npos)
                {
                    text.replace(position, 2, " | ");
                }

                Add(level, channel.empty() ? defaultChannel : channel, text);
                return;
            }
        }

        AddClassified(defaultChannel, line);
    }

    void EditorConsole::Clear(const std::string& channel)
    {
        std::lock_guard<std::mutex> lock(m_Mutex);

        if (channel.empty())
        {
            m_Lines.clear();
            return;
        }

        m_Lines.erase(std::remove_if(m_Lines.begin(), m_Lines.end(), [&channel](const ConsoleLine& line) { return line.channel == channel; }), m_Lines.end());
    }

    void EditorConsole::FocusChannel(const std::string& channel)
    {
        m_PendingFocus = channel;
    }

    ConsoleLevel EditorConsole::Classify(const std::string& text)
    {
        const std::string lower = ToLower(text);

        const char* errorMarkers[] = { ": error", "fatal error", "error c", "error lnk", "[error", "error:", "exception", "access violation" };
        const char* warningMarkers[] = { ": warning", "warning c", "[warn", "warning:" };

        for (const char* marker : errorMarkers)
        {
            if (lower.find(marker) != std::string::npos)
            {
                return ConsoleLevel::Error;
            }
        }

        for (const char* marker : warningMarkers)
        {
            if (lower.find(marker) != std::string::npos)
            {
                return ConsoleLevel::Warning;
            }
        }

        return ConsoleLevel::Info;
    }

    bool EditorConsole::ExtractTag(std::string& channel, std::string& text)
    {
        if (text.size() < 4 || text[0] != '[')
        {
            return false;
        }

        const size_t close = text.find(']');

        if (close == std::string::npos || close < 3 || close > 17)
        {
            return false;
        }

        const std::string tag = text.substr(1, close - 1);

        if (!std::isalpha(static_cast<unsigned char>(tag[0])))
        {
            return false;
        }

        for (char c : tag)
        {
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
            {
                return false;
            }
        }

        const std::string lower = ToLower(tag);

        if (lower == "success" || lower == "warning" || lower == "warn" || lower == "error" || lower == "err" || lower == "info" || lower == "message")
        {
            return false;
        }

        channel = tag;

        size_t start = close + 1;

        while (start < text.size() && text[start] == ' ')
        {
            ++start;
        }

        text = text.substr(start);
        return true;
    }

    void EditorConsole::DrawLines(const std::string& tabName, const std::string& channelFilter)
    {
        const std::string filter = ToLower(m_Filter);

        if (ImGui::BeginChild(("##lines_" + tabName).c_str(), ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar))
        {
            std::lock_guard<std::mutex> lock(m_Mutex);

            int index = 0;

            for (const ConsoleLine& line : m_Lines)
            {
                ++index;

                if (!channelFilter.empty() && line.channel != channelFilter)
                {
                    continue;
                }

                const bool isInfo = line.level == ConsoleLevel::Info || line.level == ConsoleLevel::Success;

                if ((isInfo && !m_ShowInfo) || (line.level == ConsoleLevel::Warning && !m_ShowWarnings) || (line.level == ConsoleLevel::Error && !m_ShowErrors))
                {
                    continue;
                }

                if (!filter.empty() && ToLower(line.text).find(filter) == std::string::npos)
                {
                    continue;
                }

                ImVec4 color(0.85f, 0.85f, 0.85f, 1.0f);

                if (line.level == ConsoleLevel::Success)
                {
                    color = ImVec4(0.45f, 0.9f, 0.5f, 1.0f);
                }
                else if (line.level == ConsoleLevel::Warning)
                {
                    color = ImVec4(1.0f, 0.8f, 0.3f, 1.0f);
                }
                else if (line.level == ConsoleLevel::Error)
                {
                    color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f);
                }

                ImGui::PushID(index);
                ImGui::PushStyleColor(ImGuiCol_Text, color);

                if (channelFilter.empty())
                {
                    ImGui::Text("[%s] %s", line.channel.c_str(), line.text.c_str());
                }
                else
                {
                    ImGui::TextUnformatted(line.text.c_str());
                }

                ImGui::PopStyleColor();

                if (ImGui::BeginPopupContextItem("##lineMenu"))
                {
                    if (ImGui::MenuItem("Copy line"))
                    {
                        ImGui::SetClipboardText(line.text.c_str());
                    }

                    ImGui::EndPopup();
                }

                ImGui::PopID();
            }

            if (m_AutoScroll)
            {
                ImGui::SetScrollHereY(1.0f);
            }
        }

        ImGui::EndChild();
    }

    void EditorConsole::Draw(bool* open)
    {

        if (m_RequestFocus)
        {
            ImGui::SetNextWindowFocus();
        }

        if (!ImGui::Begin("Console", open))
        {
            ImGui::End();
            return;
        }

        if (m_RequestFocus)
        {
            ImGui::FocusWindow(ImGui::GetCurrentWindow());
            m_RequestFocus = false;
        }

        if (ImGui::Button("Clear"))
        {
            Clear(m_CurrentTab == "All" ? std::string() : m_CurrentTab);
        }

        ImGui::SameLine();
        ImGui::Checkbox("Auto-scroll", &m_AutoScroll);
        ImGui::SameLine();
        ImGui::Checkbox("Info", &m_ShowInfo);
        ImGui::SameLine();
        ImGui::Checkbox("Warnings", &m_ShowWarnings);
        ImGui::SameLine();
        ImGui::Checkbox("Errors", &m_ShowErrors);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180.0f);
        ImGui::InputTextWithHint("##consoleFilter", "Filter...", m_Filter, sizeof(m_Filter));

        std::vector<std::string> channels;
        std::unordered_map<std::string, int> errorCounts;
        int totalErrors = 0;

        {
            std::lock_guard<std::mutex> lock(m_Mutex);
            channels = m_Channels;

            for (const ConsoleLine& line : m_Lines)
            {
                if (line.level == ConsoleLevel::Error)
                {
                    ++errorCounts[line.channel];
                    ++totalErrors;
                }
            }
        }

        const auto drawTab = [this](const std::string& name, const std::string& filter, int errors)
            {
                std::string label = errors > 0 ? name + " (" + std::to_string(errors) + ")" : name;
                label += "###tab_" + name;

                ImGuiTabItemFlags flags = ImGuiTabItemFlags_None;

                if (m_PendingFocus == name)
                {
                    flags |= ImGuiTabItemFlags_SetSelected;
                    m_PendingFocus.clear();
                }

                if (errors > 0)
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
                }

                const bool opened = ImGui::BeginTabItem(label.c_str(), nullptr, flags);

                if (errors > 0)
                {
                    ImGui::PopStyleColor();
                }

                if (opened)
                {
                    m_CurrentTab = name;
                    DrawLines(name, filter);
                    ImGui::EndTabItem();
                }
            };

        if (ImGui::BeginTabBar("##consoleTabs"))
        {
            drawTab("All", std::string(), totalErrors);

            for (const std::string& channel : channels)
            {
                const auto found = errorCounts.find(channel);
                drawTab(channel, channel, found == errorCounts.end() ? 0 : found->second);
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}