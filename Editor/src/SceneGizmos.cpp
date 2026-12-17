#include "SceneGizmos.h"

#include "Camera2DUtils.h"
#include "Engine.h"
#include "Entity.h"
#include "IWorld.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float kAxisLength = 70.0f;
    constexpr float kHandleRadius = 7.0f;
    constexpr float kRingRadius = 62.0f;
    constexpr float kHitTolerance = 7.0f;
    constexpr float kMoveSnap = 0.25f;
    constexpr float kRotateSnap = 0.2617994f; // 15 degrees
    constexpr float kScaleSnap = 0.1f;
    constexpr float kMinScaleFactor = 0.01f;

    ImVec2 VAdd(const ImVec2& a, const ImVec2& b) { return ImVec2(a.x + b.x, a.y + b.y); }
    ImVec2 VSub(const ImVec2& a, const ImVec2& b) { return ImVec2(a.x - b.x, a.y - b.y); }
    ImVec2 VMul(const ImVec2& a, float s) { return ImVec2(a.x * s, a.y * s); }
    float VLength(const ImVec2& a) { return std::sqrt(a.x * a.x + a.y * a.y); }

    ImVec2 VNormalized(const ImVec2& a)
    {
        const float length = VLength(a);
        return length > 1e-5f ? ImVec2(a.x / length, a.y / length) : ImVec2(1.0f, 0.0f);
    }

    float Snap(float value, float step)
    {
        return std::round(value / step) * step;
    }

    float DistanceToSegment(const ImVec2& p, const ImVec2& a, const ImVec2& b)
    {
        const ImVec2 ab = VSub(b, a);
        const float lengthSquared = ab.x * ab.x + ab.y * ab.y;
        float t = lengthSquared > 0.0f ? ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / lengthSquared : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        return VLength(VSub(p, VAdd(a, VMul(ab, t))));
    }
}

bool buki::SceneViewMapper::FromLastItem(const EditorState& state, SceneViewMapper& out)
{
    out.imageMin = ImGui::GetItemRectMin();
    out.imageSize = ImGui::GetItemRectSize();

    if (out.imageSize.x <= 0.0f || out.imageSize.y <= 0.0f || state.sceneFramebufferWidth <= 0 || state.sceneFramebufferHeight <= 0)
    {
        return false;
    }

    const auto& settings = state.scenePreviewSession.cameraSettings;

    out.camera = Camera2D{};
    out.camera.position = { settings.position.x, settings.position.y };
    out.camera.zoom = std::clamp(settings.zoom, 0.05f, 32.0f);
    out.camera.viewportWidth = static_cast<float>(state.sceneFramebufferWidth);
    out.camera.viewportHeight = static_cast<float>(state.sceneFramebufferHeight);

    out.toImageX = out.imageSize.x / out.camera.viewportWidth;
    out.toImageY = out.imageSize.y / out.camera.viewportHeight;
    return true;
}

ImVec2 buki::SceneViewMapper::WorldToImage(const Vector2& world)
{
    const glm::vec2 screen = WorldToScreen(glm::vec2{ world.x, world.y }, camera);
    return ImVec2(imageMin.x + screen.x * toImageX, imageMin.y + screen.y * toImageY);
}

// The camera has no rotation, so the mapping is affine. Invert it from two sample axes
// instead of depending on a ScreenToWorld helper.
buki::Vector2 buki::SceneViewMapper::ImageToWorld(const ImVec2& image)
{
    const Vector2 base{ camera.position.x, camera.position.y };
    const ImVec2 origin = WorldToImage(base);
    const ImVec2 unitX = WorldToImage(base + Vector2{ 1.0f, 0.0f });
    const ImVec2 unitY = WorldToImage(base + Vector2{ 0.0f, 1.0f });

    const float a = unitX.x - origin.x;
    const float b = unitY.x - origin.x;
    const float c = unitX.y - origin.y;
    const float d = unitY.y - origin.y;
    const float determinant = a * d - b * c;

    if (std::fabs(determinant) < 1e-8f)
    {
        return base;
    }

    const float px = image.x - origin.x;
    const float py = image.y - origin.y;

    return base + Vector2{ (d * px - b * py) / determinant, (-c * px + a * py) / determinant };
}

void buki::SceneGizmos::DrawToolbar()
{
    struct ToolButton
    {
        SceneTool tool;
        const char* label;
    };

    static const ToolButton buttons[] =
    {
        { SceneTool::Select, "Q Select" },
        { SceneTool::Move, "W Move" },
        { SceneTool::Rotate, "E Rotate" },
        { SceneTool::Scale, "R Scale" },
    };

    for (int i = 0; i < 4; ++i)
    {
        if (i > 0)
        {
            ImGui::SameLine();
        }

        const bool active = m_Tool == buttons[i].tool;

        if (active)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        }

        if (ImGui::Button(buttons[i].label))
        {
            m_Tool = buttons[i].tool;
        }

        if (active)
        {
            ImGui::PopStyleColor();
        }
    }
}

void buki::SceneGizmos::HandleShortcuts()
{
    const ImGuiIO& io = ImGui::GetIO();

    if (!ImGui::IsWindowHovered() || io.WantTextInput || io.KeyCtrl || io.KeyAlt ||
        ImGui::IsMouseDown(ImGuiMouseButton_Right) || m_Active != Handle::None)
    {
        return;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Q, false)) m_Tool = SceneTool::Select;
    if (ImGui::IsKeyPressed(ImGuiKey_W, false)) m_Tool = SceneTool::Move;
    if (ImGui::IsKeyPressed(ImGuiKey_E, false)) m_Tool = SceneTool::Rotate;
    if (ImGui::IsKeyPressed(ImGuiKey_R, false)) m_Tool = SceneTool::Scale;
}

void buki::SceneGizmos::Update(EditorState& state, bool hovered)
{
    SceneViewMapper view;

    if (!SceneViewMapper::FromLastItem(state, view))
    {
        m_Active = Handle::None;
        m_Hovered = Handle::None;
        return;
    }

    const std::vector<Entity*> allEntities = Engine::Get().World().GetEntitiesInWorld();

    std::vector<Entity*> selection;

    for (Entity* entity : state.selectedEntities)
    {
        if (entity != nullptr && std::find(allEntities.begin(), allEntities.end(), entity) != allEntities.end())
        {
            selection.push_back(entity);
        }
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->PushClipRect(view.imageMin, ImVec2(view.imageMin.x + view.imageSize.x, view.imageMin.y + view.imageSize.y), true);

    for (Entity* entity : selection)
    {
        DrawSelectionOutline(drawList, view, entity, entity == state.activeEntity);
    }

    const ImGuiIO& io = ImGui::GetIO();
    const bool leftClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    bool gizmoUsedClick = false;

    if (selection.empty() || m_Tool == SceneTool::Select)
    {
        m_Active = Handle::None;
        m_Hovered = Handle::None;
    }
    else
    {
        Vector2 pivot{ 0.0f, 0.0f };

        for (Entity* entity : selection)
        {
            pivot += entity->Tm().GetPosition();
        }

        pivot /= static_cast<float>(selection.size());

        const Geometry geometry = MakeGeometry(view, pivot);

        if (m_Active == Handle::None)
        {
            m_Hovered = hovered ? HitTest(geometry, io.MousePos) : Handle::None;

            if (m_Hovered != Handle::None && leftClicked)
            {
                BeginDrag(view, selection, pivot, geometry);
                gizmoUsedClick = true;
            }
        }

        if (m_Active != Handle::None)
        {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                ApplyDrag(view, state);
            }
            else
            {
                m_Active = Handle::None;
                m_Items.clear();
            }
        }

        DrawGizmo(drawList, geometry);
    }

    if (hovered && leftClicked && !gizmoUsedClick && m_Hovered == Handle::None && m_Active == Handle::None)
    {
        Pick(state, view, allEntities);
    }

    drawList->PopClipRect();
}

buki::SceneGizmos::Geometry buki::SceneGizmos::MakeGeometry(SceneViewMapper& view, const Vector2& pivot)
{
    Geometry geometry;
    geometry.pivot = view.WorldToImage(pivot);
    geometry.dirX = VNormalized(VSub(view.WorldToImage(pivot + Vector2{ 1.0f, 0.0f }), geometry.pivot));
    geometry.dirY = VNormalized(VSub(view.WorldToImage(pivot + Vector2{ 0.0f, 1.0f }), geometry.pivot));
    geometry.endX = VAdd(geometry.pivot, VMul(geometry.dirX, kAxisLength));
    geometry.endY = VAdd(geometry.pivot, VMul(geometry.dirY, kAxisLength));
    return geometry;
}

buki::SceneGizmos::Handle buki::SceneGizmos::HitTest(const Geometry& g, const ImVec2& mouse) const
{
    const bool overCenter =
        std::fabs(mouse.x - g.pivot.x) <= kHandleRadius + 2.0f &&
        std::fabs(mouse.y - g.pivot.y) <= kHandleRadius + 2.0f;

    switch (m_Tool)
    {
    case SceneTool::Move:
        if (overCenter) return Handle::Free;
        if (DistanceToSegment(mouse, g.pivot, g.endX) <= kHitTolerance) return Handle::AxisX;
        if (DistanceToSegment(mouse, g.pivot, g.endY) <= kHitTolerance) return Handle::AxisY;
        break;

    case SceneTool::Scale:
        if (overCenter) return Handle::Uniform;
        if (DistanceToSegment(mouse, g.pivot, g.endX) <= kHitTolerance + 2.0f) return Handle::AxisX;
        if (DistanceToSegment(mouse, g.pivot, g.endY) <= kHitTolerance + 2.0f) return Handle::AxisY;
        break;

    case SceneTool::Rotate:
    {
        const float distance = VLength(VSub(mouse, g.pivot));
        if (std::fabs(distance - kRingRadius) <= kHitTolerance) return Handle::Ring;
        break;
    }

    default:
        break;
    }

    return Handle::None;
}

void buki::SceneGizmos::BeginDrag(SceneViewMapper& view, const std::vector<Entity*>& selection, const Vector2& pivot, const Geometry& geometry)
{
    m_Active = m_Hovered;
    m_Pivot = pivot;
    m_DragStartMouse = view.ImageToWorld(ImGui::GetIO().MousePos);

    const Vector2 a = view.ImageToWorld(geometry.pivot);
    const Vector2 b = view.ImageToWorld(ImVec2(geometry.pivot.x + 1.0f, geometry.pivot.y));
    m_WorldPerPixel = Vector2::Distance(a, b);

    m_Items.clear();

    for (Entity* entity : selection)
    {
        const Transform& t = entity->Tm();
        m_Items.push_back({ entity, t.GetPosition(), t.GetScale(), t.GetRotation().GetRadians() });
    }
}

void buki::SceneGizmos::ApplyDrag(SceneViewMapper& view, EditorState& state)
{
    const ImGuiIO& io = ImGui::GetIO();
    const Vector2 mouse = view.ImageToWorld(io.MousePos);

    switch (m_Tool)
    {
    case SceneTool::Move:
    {
        Vector2 delta = mouse - m_DragStartMouse;

        if (m_Active == Handle::AxisX) delta.y = 0.0f;
        if (m_Active == Handle::AxisY) delta.x = 0.0f;

        if (io.KeyCtrl)
        {
            delta.x = Snap(delta.x, kMoveSnap);
            delta.y = Snap(delta.y, kMoveSnap);
        }

        for (DragItem& item : m_Items)
        {
            item.entity->Tm().SetPosition(item.position + delta);
            item.entity->SyncPhysicsTransform();
        }
        break;
    }

    case SceneTool::Rotate:
    {
        const Vector2 from = m_DragStartMouse - m_Pivot;
        const Vector2 to = mouse - m_Pivot;

        float angle = std::atan2(to.y, to.x) - std::atan2(from.y, from.x);

        if (io.KeyCtrl)
        {
            angle = Snap(angle, kRotateSnap);
        }

        const float c = std::cos(angle);
        const float s = std::sin(angle);

        for (DragItem& item : m_Items)
        {
            const Vector2 relative = item.position - m_Pivot;

            item.entity->Tm().SetPosition(m_Pivot + Vector2{ relative.x * c - relative.y * s, relative.x * s + relative.y * c });
            item.entity->Tm().SetRotation(item.rotation + angle);
            item.entity->SyncPhysicsTransform();
        }
        break;
    }

    case SceneTool::Scale:
    {
        const float length = std::max(kAxisLength * m_WorldPerPixel, 1e-4f);
        const Vector2 from = m_DragStartMouse - m_Pivot;
        const Vector2 to = mouse - m_Pivot;

        float factorX = 1.0f;
        float factorY = 1.0f;

        if (m_Active == Handle::AxisX)
        {
            factorX = 1.0f + (to.x - from.x) / length;
        }
        else if (m_Active == Handle::AxisY)
        {
            factorY = 1.0f + (to.y - from.y) / length;
        }
        else
        {
            factorX = factorY = 1.0f + ((to.x - from.x) + (to.y - from.y)) / (2.0f * length);
        }

        if (io.KeyCtrl)
        {
            factorX = Snap(factorX, kScaleSnap);
            factorY = Snap(factorY, kScaleSnap);
        }

        factorX = std::max(factorX, kMinScaleFactor);
        factorY = std::max(factorY, kMinScaleFactor);

        for (DragItem& item : m_Items)
        {
            item.entity->SetScale(Vector2{ item.scale.x * factorX, item.scale.y * factorY });
        }
        break;
    }

    default:
        break;
    }

    state.MarkSceneDirty();
}

void buki::SceneGizmos::DrawGizmo(ImDrawList* drawList, const Geometry& g) const
{
    const ImU32 highlight = IM_COL32(255, 225, 70, 255);
    const ImU32 white = IM_COL32(240, 240, 240, 255);

    const auto colorFor = [&](Handle handle, ImU32 normal)
        {
            return (m_Hovered == handle || m_Active == handle) ? highlight : normal;
        };

    if (m_Tool == SceneTool::Rotate)
    {
        drawList->AddCircle(g.pivot, kRingRadius, colorFor(Handle::Ring, IM_COL32(90, 170, 255, 255)), 64, 2.5f);

        if (m_Active == Handle::Ring)
        {
            drawList->AddLine(g.pivot, ImGui::GetIO().MousePos, IM_COL32(255, 225, 70, 200), 1.5f);
        }

        drawList->AddCircleFilled(g.pivot, 3.0f, white);
        return;
    }

    const bool scaling = m_Tool == SceneTool::Scale;

    const auto drawAxis = [&](const ImVec2& end, const ImVec2& dir, Handle handle, ImU32 baseColor)
        {
            const ImU32 color = colorFor(handle, baseColor);
            drawList->AddLine(g.pivot, end, color, 2.5f);

            if (scaling)
            {
                drawList->AddRectFilled(ImVec2(end.x - kHandleRadius, end.y - kHandleRadius), ImVec2(end.x + kHandleRadius, end.y + kHandleRadius), color);
            }
            else
            {
                const ImVec2 base = VSub(end, VMul(dir, 12.0f));
                const ImVec2 perpendicular(-dir.y, dir.x);
                drawList->AddTriangleFilled(end, VAdd(base, VMul(perpendicular, 5.0f)), VSub(base, VMul(perpendicular, 5.0f)), color);
            }
        };

    drawAxis(g.endX, g.dirX, Handle::AxisX, IM_COL32(235, 70, 70, 255));
    drawAxis(g.endY, g.dirY, Handle::AxisY, IM_COL32(90, 210, 90, 255));

    const ImVec2 centerMin(g.pivot.x - kHandleRadius, g.pivot.y - kHandleRadius);
    const ImVec2 centerMax(g.pivot.x + kHandleRadius, g.pivot.y + kHandleRadius);

    drawList->AddRectFilled(centerMin, centerMax, IM_COL32(255, 255, 255, 50));
    drawList->AddRect(centerMin, centerMax, colorFor(scaling ? Handle::Uniform : Handle::Free, white), 0.0f, 0, 2.0f);
}

void buki::SceneGizmos::DrawSelectionOutline(ImDrawList* drawList, SceneViewMapper& view, Entity* entity, bool active)
{
    const ImU32 color = active ? IM_COL32(255, 170, 40, 255) : IM_COL32(90, 170, 255, 255);
    static const float signs[4][2] = { { -1.0f, -1.0f },{ 1.0f, -1.0f },{ 1.0f, 1.0f },{ -1.0f, 1.0f } };

    for (const OrientedBox& box : entity->GetBounds())
    {
        const float c = std::cos(box.rotation);
        const float s = std::sin(box.rotation);

        ImVec2 points[4];

        for (int i = 0; i < 4; ++i)
        {
            const float lx = signs[i][0] * box.halfSize.x;
            const float ly = signs[i][1] * box.halfSize.y;
            points[i] = view.WorldToImage(box.center + Vector2{ lx * c - ly * s, lx * s + ly * c });
        }

        drawList->AddPolyline(points, 4, color, ImDrawFlags_Closed, active ? 2.0f : 1.5f);
    }
}

void buki::SceneGizmos::Pick(EditorState& state, SceneViewMapper& view, const std::vector<Entity*>& allEntities)
{
    const Vector2 point = view.ImageToWorld(ImGui::GetIO().MousePos);
    Entity* hit = nullptr;

    // The world list is sorted by Z for drawing, so walk it backwards to find the topmost entity.
    for (auto it = allEntities.rbegin(); it != allEntities.rend(); ++it)
    {
        Entity* entity = *it;

        if (entity != nullptr && entity->IsEnabled() && entity->ContainsPoint(point))
        {
            hit = entity;
            break;
        }
    }

    const ImGuiIO& io = ImGui::GetIO();

    if (io.KeyCtrl)
    {
        if (hit != nullptr) state.ToggleSelection(hit);
    }
    else if (io.KeyShift)
    {
        if (hit != nullptr) state.AddToSelection(hit);
    }
    else if (hit != nullptr)
    {
        state.SelectOnly(hit);
    }
    else
    {
        state.ClearSelection();
    }
}