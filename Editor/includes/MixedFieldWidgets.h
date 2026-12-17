#pragma once

#include "imgui.h"
#include "imgui_internal.h"
#include "BukiContainers.h"

#include <algorithm>
#include <unordered_map>

namespace buki::MixedFields
{
    // changed: the user edited the field this frame.
    // assign:  typed value (or the values were not mixed). Set every entity to the new value.
    // otherwise the user dragged a mixed field. Add delta to every entity.
    template<typename T>
    struct Edit
    {
        bool changed = false;
        bool assign = false;
        T delta{};
    };

    template<typename T>
    T Apply(const Edit<T>& edit, T current, T typed)
    {
        return edit.assign ? typed : static_cast<T>(current + edit.delta);
    }

    inline void DrawDash()
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const ImVec2 size = ImGui::CalcTextSize("-");

        ImGui::GetWindowDrawList()->AddText(
            ImVec2(min.x + (max.x - min.x - size.x) * 0.5f, min.y + (max.y - min.y - size.y) * 0.5f),
            ImGui::GetColorU32(ImGuiCol_Text),
            "-");
    }

    inline Edit<float> MixedDragFloat(const char* id, bool mixed, float& value, float speed = 0.1f, const char* format = "%.3f", float width = 0.0f)
    {
        Edit<float> result;
        const float original = value;

        ImGui::PushID(id);
        ImGui::SetNextItemWidth(width > 0.0f ? width : ImGui::GetContentRegionAvail().x);

        const ImGuiID widgetId = ImGui::GetID("##Value");
        const bool hideNumber = mixed && !ImGui::TempInputIsActive(widgetId);

        if (hideNumber)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        }

        const bool edited = ImGui::DragFloat("##Value", &value, speed, 0.0f, 0.0f, format, ImGuiSliderFlags_NoRoundToFormat);

        if (hideNumber)
        {
            ImGui::PopStyleColor();
            DrawDash();
        }

        result.changed = edited;
        result.assign = edited && (!mixed || ImGui::TempInputIsActive(widgetId));
        result.delta = edited ? value - original : 0.0f;

        ImGui::PopID();
        return result;
    }

    inline Edit<int> MixedDragInt(const char* id, bool mixed, int& value, float speed = 1.0f, float width = 0.0f)
    {
        Edit<int> result;
        const int original = value;

        ImGui::PushID(id);
        ImGui::SetNextItemWidth(width > 0.0f ? width : ImGui::GetContentRegionAvail().x);

        const ImGuiID widgetId = ImGui::GetID("##Value");
        const bool hideNumber = mixed && !ImGui::TempInputIsActive(widgetId);

        if (hideNumber)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        }

        const bool edited = ImGui::DragInt("##Value", &value, speed);

        if (hideNumber)
        {
            ImGui::PopStyleColor();
            DrawDash();
        }

        result.changed = edited;
        result.assign = edited && (!mixed || ImGui::TempInputIsActive(widgetId));
        result.delta = edited ? value - original : 0;

        ImGui::PopID();
        return result;
    }

    // Absolute control, so an edit always assigns. The number is shown while the slider is held.

    struct Vector2Edit
    {
        Edit<float> x;
        Edit<float> y;

        bool Changed() const { return x.changed || y.changed; }
    };


    struct RectEdit
    {
        Edit<float> x;
        Edit<float> y;
        Edit<float> w;
        Edit<float> h;

        bool Changed() const { return x.changed || y.changed || w.changed || h.changed; }
    };

    inline Vector2Edit MixedDragVector2(const char* id, bool mixedX, bool mixedY, Vector2& value, float speed = 0.1f, const char* format = "%.3f")
    {
        Vector2Edit result;

        ImGui::PushID(id);

        const float axisWidth = 14.0f;
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float fieldWidth = std::max(20.0f, (ImGui::GetContentRegionAvail().x - axisWidth * 2.0f - spacing * 3.0f) * 0.5f);

        ImGui::TextUnformatted("X");
        ImGui::SameLine();
        result.x = MixedDragFloat("X", mixedX, value.x, speed, format, fieldWidth);

        ImGui::SameLine();
        ImGui::TextUnformatted("Y");
        ImGui::SameLine();
        result.y = MixedDragFloat("Y", mixedY, value.y, speed, format, fieldWidth);

        ImGui::PopID();
        return result;
    }

    inline bool MixedSliderInt(const char* id, bool mixed, int& value, int minValue, int maxValue)
    {
        ImGui::PushID(id);
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

        const ImGuiID widgetId = ImGui::GetID("##Value");
        const bool hideNumber = mixed && ImGui::GetActiveID() != widgetId;

        if (hideNumber)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        }

        const bool edited = ImGui::SliderInt("##Value", &value, minValue, maxValue);

        if (hideNumber)
        {
            ImGui::PopStyleColor();
            DrawDash();
        }

        ImGui::PopID();
        return edited;
    }
    inline RectEdit MixedDragRect(const char* id, bool mixedX, bool mixedY, bool mixedW, bool mixedH, RectF& value, float speed = 0.1f, const char* format = "%.1f")
    {
        RectEdit result;

        ImGui::PushID(id);

        const float avail = ImGui::GetContentRegionAvail().x;
        const float axisWidth = 14.0f;
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const bool compact = avail < 220.0f;

        const float fieldWidth = compact
            ? std::max(20.0f, (avail - axisWidth * 2.0f - spacing * 3.0f) * 0.5f)
            : std::max(18.0f, (avail - axisWidth * 4.0f - spacing * 7.0f) * 0.25f);

        ImGui::TextUnformatted("X");
        ImGui::SameLine();
        result.x = MixedDragFloat("X", mixedX, value.x, speed, format, fieldWidth);

        ImGui::SameLine();
        ImGui::TextUnformatted("Y");
        ImGui::SameLine();
        result.y = MixedDragFloat("Y", mixedY, value.y, speed, format, fieldWidth);

        if (!compact)
        {
            ImGui::SameLine();
        }

        ImGui::TextUnformatted("W");
        ImGui::SameLine();
        result.w = MixedDragFloat("W", mixedW, value.w, speed, format, fieldWidth);

        ImGui::SameLine();
        ImGui::TextUnformatted("H");
        ImGui::SameLine();
        result.h = MixedDragFloat("H", mixedH, value.h, speed, format, fieldWidth);

        ImGui::PopID();
        return result;
    }
}