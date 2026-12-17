#pragma once

#include "BukiContainers.h"
#include "Camera2D.h"
#include "EditorState.h"
#include "imgui.h"

#include <vector>

namespace buki
{
    class Entity;

    enum class SceneTool
    {
        Select,
        Move,
        Rotate,
        Scale
    };

    // Maps between world space and the screen rectangle of the scene image.
    // Build it right after the image was submitted, because it reads the last item rect.
    struct SceneViewMapper
    {
        ImVec2 imageMin{};
        ImVec2 imageSize{};
        Camera2D camera;
        float toImageX = 1.0f;
        float toImageY = 1.0f;

        static bool FromLastItem(const EditorState& state, SceneViewMapper& out);

        ImVec2 WorldToImage(const Vector2& world);
        Vector2 ImageToWorld(const ImVec2& image);
    };

    class SceneGizmos
    {
    public:
        SceneTool Tool() const { return m_Tool; }

        void DrawToolbar();
        void HandleShortcuts();
        void Update(EditorState& state, bool hovered);


    private:
        enum class Handle
        {
            None,
            Free,
            AxisX,
            AxisY,
            Ring,
            Uniform
        };

        struct Geometry
        {
            ImVec2 pivot{};
            ImVec2 dirX{};
            ImVec2 dirY{};
            ImVec2 endX{};
            ImVec2 endY{};
        };

        struct DragItem
        {
            Entity* entity = nullptr;
            Vector2 position;
            Vector2 scale;
            float rotation = 0.0f;
        };

        static Geometry MakeGeometry(SceneViewMapper& view, const Vector2& pivot);
        Handle HitTest(const Geometry& geometry, const ImVec2& mouse) const;
        void BeginDrag(SceneViewMapper& view, const std::vector<Entity*>& selection, const Vector2& pivot, const Geometry& geometry);
        void ApplyDrag(SceneViewMapper& view, EditorState& state);
        void DrawGizmo(ImDrawList* drawList, const Geometry& geometry) const;
        static void DrawSelectionOutline(ImDrawList* drawList, SceneViewMapper& view, Entity* entity, bool active);
        static void Pick(EditorState& state, SceneViewMapper& view, const std::vector<Entity*>& allEntities);

        SceneTool m_Tool = SceneTool::Move;
        Handle m_Hovered = Handle::None;
        Handle m_Active = Handle::None;
        std::vector<DragItem> m_Items;
        Vector2 m_DragStartMouse;
        Vector2 m_Pivot;
        float m_WorldPerPixel = 1.0f;

        // MARQUEE SELECTION
        enum class MarqueeMode
        {
            Replace,
            Add,
            Toggle
        };

        void UpdateMarquee(
            EditorState& state,
            SceneViewMapper& view,
            const std::vector<Entity*>& allEntities,
            bool hovered,
            bool canStart);

        static Entity* FindEntityAt(
            SceneViewMapper& view,
            const std::vector<Entity*>& allEntities,
            const ImVec2& mouse);

        bool m_MarqueePending = false;
        bool m_MarqueeDragging = false;

        ImVec2 m_MarqueeStart{};
        ImVec2 m_MarqueeEnd{};

        MarqueeMode m_MarqueeMode = MarqueeMode::Replace;
        std::vector<Entity*> m_MarqueeInitialSelection;
        Entity* m_MarqueeInitialActive = nullptr;
    };
}