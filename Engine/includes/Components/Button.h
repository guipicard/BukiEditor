#pragma once

#include "Component.h"
#include "IUpdatable.h"
#include "IDrawable.h"
#include "Graphics/Texture2D.h"
#include "Graphics/Font2D.h"
#include "BukiContainers.h"
#include "PropertyInfo.h"

#include <functional>
#include <string>

namespace buki
{
    struct ButtonStyle
    {
        Color textColor{ 1.0f, 1.0f, 1.0f, 1.0f };
        Color textHoverColor{ 1.0f, 1.0f, 0.6f, 1.0f };

        Color backgroundColor{ 1.0f, 1.0f, 1.0f, 1.0f };
        Color backgroundHoverColor{ 1.0f, 1.0f, 1.0f, 1.0f };

        Color outlineColor{ 0.0f, 1.0f, 0.0f, 1.0f };
        Color outlineHoverColor{ 1.0f, 1.0f, 0.0f, 1.0f };

        Vector2 padding{ 0.25f, 0.15f };
        Vector2 textOffset{ 0.0f, 0.0f };

        bool showBackground = true;
        bool fitToText = true;
        bool drawOutline = false;
        bool drawOutlineOnHoverOnly = true;
        bool centerTextX = true;
        bool centerTextY = true;
        bool centerTextVisuallyY = true;
    };

    struct StaticFunctionBinding
    {
        std::string scriptTypeName;
        std::string functionName;

        bool IsEmpty() const
        {
            return scriptTypeName.empty() || functionName.empty();
        }

        void SetEmpty()
        {
            scriptTypeName.clear();
            functionName.clear();
        }
    };

    class Button final : public Component, public IUpdatable, public IDrawable
    {
    public:
        explicit Button(Entity* entity);
        ~Button() override = default;

        void Start() override;
        void Update(float dt) override;
        void Draw(float alpha) override;
        void Destroy() override;

        void Initialize() override;
        void Refresh() override;

        void SetText(const std::string& text)
        {
            if (m_Text == text)
            {
                return;
            }

            m_Text = text;
            MarkDirty();
        }
        const std::string& GetText() const { return m_Text; }

        void SetFontPath(const std::string& path)
        {
            if (m_FontPath == path)
            {
                return;
            }

            m_FontPath = path;
            MarkDirty();
        }
        const std::string& GetFontPath() const { return m_FontPath; }

        void SetFontSize(int size)
        {
            if (m_FontSize == size)
            {
                return;
            }

            m_FontSize = size;
            MarkDirty();
        }
        int GetFontSize() const { return m_FontSize; }

        void SetBackgroundImage(const std::string& path)
        {
            if (m_BackgroundImagePath == path)
            {
                return;
            }

            m_BackgroundImagePath = path;
            MarkDirty();
        }
        const std::string& GetBackgroundImage() const { return m_BackgroundImagePath; }

        void SetStyle(const ButtonStyle& style)
        {
            m_Style = style;
            MarkDirty();
        }
        ButtonStyle& Style()
        {
            MarkDirty();
            return m_Style;
        }
        const ButtonStyle& Style() const { return m_Style; }

        Vector2 GetPosition() const;
        Vector2 GetSize() const;
        Vector2 GetTextSize() const;
        RectF GetBounds() const;

        bool IsHovered() const { return m_Hovered; }
        bool IsPressed() const { return m_PressedInside; }

        void SetOnClick(const std::function<void()>& callback) { m_OnClick = callback; }

        void SetOnClickBinding(const StaticFunctionBinding& binding) { m_OnClickBinding = binding; }
        StaticFunctionBinding& GetOnClickBinding() { return m_OnClickBinding; }
        const StaticFunctionBinding& GetOnClickBinding() const { return m_OnClickBinding; }

        bool TryGetWorldBounds(OrientedBox& out) const override;
        
        const std::vector<PropertyInfo>& GetProperties() const
        {
            static std::vector<PropertyInfo> properties =
            {
                BUKI_PROP_STRING_GROUPED("text", Button, m_Text, "Text"),
                BUKI_PROP_FONT_GROUPED("fontPath", Button, m_FontPath, "Text"),
                BUKI_PROP_INT_GROUPED("fontSize", Button, m_FontSize, "Text"),
                BUKI_PROP_VECTOR2_GROUPED("size", Button, m_Size, "Layout"),

                BUKI_PROP_IMAGE_GROUPED("backgroundImagePath", Button, m_BackgroundImagePath, "Background"),

                BUKI_PROP_NESTED_COLOR_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "textColor", textColor), "Text"),
                BUKI_PROP_NESTED_COLOR_GROUPED(((BUKI_FIELD_NESTED(Button, "style", m_Style, "textHoverColor", textHoverColor))), "Text"),
                BUKI_PROP_NESTED_COLOR_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "backgroundColor", backgroundColor), "Background"),
                BUKI_PROP_NESTED_COLOR_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "backgroundHoverColor", backgroundHoverColor), "Background"),
                BUKI_PROP_NESTED_COLOR_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "outlineColor", outlineColor), "Outline"),
                BUKI_PROP_NESTED_COLOR_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "outlineHoverColor", outlineHoverColor), "Outline"),
                BUKI_PROP_NESTED_VECTOR2_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "padding", padding), "Layout"),
                BUKI_PROP_NESTED_VECTOR2_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "textOffset", textOffset), "Layout"),

                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "showBackground", showBackground), "Flags"),
                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "fitToText", fitToText), "Flags"),
                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "drawOutline", drawOutline), "Flags"),
                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "drawOutlineOnHoverOnly", drawOutlineOnHoverOnly), "Flags"),
                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "centerTextX", centerTextX), "Flags"),
                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "centerTextY", centerTextY), "Flags"),
                BUKI_PROP_NESTED_BOOL_GROUPED(BUKI_FIELD_NESTED(Button, "style", m_Style, "centerTextVisuallyY", centerTextVisuallyY), "Flags"),

                BUKI_PROP_ENUM_SCRIPT_GROUPED("onClick", Button, m_OnClickBinding, "OnClick"),
            };

            return properties;
        }

    private:
        void RefreshResources();
        void RefreshLayout();
        void ResolveOnClickBinding();
        bool ContainsPoint(const Vector2& point) const;

    private:
        std::string m_Text = "Button";
        std::string m_FontPath = "./fonts/Kenney/Kenney Blocks.ttf";
        std::string m_BackgroundImagePath;
        int m_FontSize = 24;

        ButtonStyle m_Style{};
        Vector2 m_Size{ 1.0f, 1.0f };

        Font2D* m_Font = nullptr;
        Texture2D* m_BackgroundTexture = nullptr;


        bool m_Hovered = false;
        bool m_PressedInside = false;

        StaticFunctionBinding m_OnClickBinding;
        std::function<void()> m_OnClick;
    };
}

