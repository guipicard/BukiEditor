#pragma once

#include "imgui.h"

#include <deque>
#include <functional>
#include <string>
#include <utility>

namespace buki
{
    class EditorActionQueue
    {
    public:
        struct Action
        {
            std::string documentName;

            // Evaluated when the action reaches the front of the queue.
            std::function<bool()> isModified;

            // Must return true only after a successful save.
            std::function<bool()> save;

            // Executes the requested operation.
            std::function<void()> execute;

            // Used for destructive operations such as Revert.
            bool alwaysConfirm = false;
            bool allowSave = true;

            std::string discardLabel = "Discard";
        };

        void Request(Action action)
        {
            m_Actions.push_back(std::move(action));
        }

        void DrawAndProcess()
        {
            if (m_Actions.empty())
            {
                return;
            }

            Action& action = m_Actions.front();

            const bool modified =
                action.isModified && action.isModified();

            const bool needsConfirmation =
                action.alwaysConfirm || modified;

            if (!needsConfirmation)
            {
                ExecuteFront();
                return;
            }

            if (!m_PromptOpen)
            {
                m_SaveError.clear();
                ImGui::OpenPopup("Unsaved Changes###EditorActionPrompt");
                m_PromptOpen = true;
            }

            bool execute = false;
            bool cancel = false;

            if (ImGui::BeginPopupModal(
                "Unsaved Changes###EditorActionPrompt",
                nullptr,
                ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextWrapped(
                    "Document: %s",
                    action.documentName.c_str());

                if (action.allowSave)
                {
                    ImGui::TextWrapped(
                        "Save changes before continuing?");
                }
                else
                {
                    ImGui::TextWrapped(
                        "Discard current changes and reload "
                        "the saved version?");
                }

                if (!m_SaveError.empty())
                {
                    ImGui::TextWrapped("%s", m_SaveError.c_str());
                }

                ImGui::Separator();

                if (action.allowSave)
                {
                    if (ImGui::Button("Save"))
                    {
                        if (action.save && action.save())
                        {
                            execute = true;
                        }
                        else
                        {
                            m_SaveError =
                                "Save failed. The operation "
                                "has not been performed.";
                        }
                    }

                    ImGui::SameLine();
                }

                if (ImGui::Button(action.discardLabel.c_str()))
                {
                    execute = true;
                }

                ImGui::SameLine();

                if (ImGui::Button("Cancel"))
                {
                    cancel = true;
                }

                if (execute || cancel)
                {
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }

            // Do not execute callbacks while the popup is being drawn.
            if (execute)
            {
                ExecuteFront();
            }
            else if (cancel)
            {
                m_Actions.pop_front();
                ResetPrompt();
            }
        }

        [[nodiscard]] bool HasPendingActions() const
        {
            return !m_Actions.empty();
        }

    private:
        void ExecuteFront()
        {
            Action action = std::move(m_Actions.front());
            m_Actions.pop_front();

            ResetPrompt();

            if (action.execute)
            {
                action.execute();
            }
        }

        void ResetPrompt()
        {
            m_PromptOpen = false;
            m_SaveError.clear();
        }

        std::deque<Action> m_Actions;
        bool m_PromptOpen = false;
        std::string m_SaveError;
    };
}