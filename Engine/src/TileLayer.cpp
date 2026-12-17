#pragma once
#include "TileLayer.h"

#include "Engine.h"
#include "Entity.h"

#include <cfloat>
#include <algorithm>

namespace buki
{
    TileLayer::TileLayer(Entity* entity)
        : Component(entity)
    {
    }

    void TileLayer::Draw(float alpha)
    {
        if (m_Atlas == nullptr || !m_Atlas->IsValid() || m_Entity == nullptr)
        {
            return;
        }

        const auto& t = m_Entity->Tm();
        const Vector2 entityPosition = t.GetPosition();
        const Vector2 scale = t.GetScale();
        const Vector2 absScale = scale.GetAbs();
        const float rotation = t.GetRotation().GetRadians();
        const bool mirrorX = scale.x < 0.0f;
        const bool mirrorY = scale.y < 0.0f;

        for (const TileDrawData& tile : m_Tiles)
        {
            const Vector2 local = m_LayerOffset + tile.localPosition;
            const Vector2 drawPos = entityPosition + Vector2{ local.x * scale.x, local.y * scale.y };
            const Vector2 baseSize = (tile.size.x > 0.0f && tile.size.y > 0.0f) ? tile.size : m_DefaultTileSize;
            const Vector2 drawSize{ baseSize.x * absScale.x, baseSize.y * absScale.y };
            const Color finalColor = MultiplyColor(m_LayerTint, tile.color);

            Graphics().DrawSprite(
                *m_Atlas,
                Camera(),
                glm::vec2{ drawPos.x, drawPos.y },
                drawSize.x,
                drawSize.y,
                tile.sourceRectPixels,
                rotation,
                tile.flipX != mirrorX,
                tile.flipY != mirrorY,
                finalColor
            );
        }
    }

    void TileLayer::Initialize()
    {
        ReloadAtlas();
    }

    void TileLayer::Refresh()
    {
        ReloadAtlas();
    }

    void TileLayer::ReloadAtlas()
    {
        m_Atlas = nullptr;

        if (!m_AtlasPath.empty())
        {
            m_Atlas = Textures().Load(m_AtlasPath);
        }

        // Tiles carry the atlas path for the editor's tile previews.
        // Component::Deserialize sets it from the atlas the same way.
        for (TileDrawData& tile : m_Tiles)
        {
            tile.texturePath = m_AtlasPath;
        }
    }

    void TileLayer::ClearTiles()
    {
        m_Tiles.clear();
    }

    void TileLayer::AddTile(const TileDrawData& tile)
    {
        m_Tiles.push_back(tile);
    }

    void TileLayer::AddTile(const Vector2& localPosition, const Vector2& size, const RectF& sourceRectPixels)
    {
        TileDrawData tile{};
        tile.localPosition = localPosition;
        tile.size = size;
        tile.sourceRectPixels = sourceRectPixels;
        m_Tiles.push_back(tile);
    }

    void TileLayer::BuildUniformStrip(
        int count,
        const Vector2& startLocalPosition,
        const Vector2& step,
        const Vector2& tileSize,
        const RectF& sourceRectPixels)
    {
        if (count <= 0)
        {
            return;
        }

        for (int i = 0; i < count; ++i)
        {
            const Vector2 pos = {
                startLocalPosition.x + step.x * static_cast<float>(i),
                startLocalPosition.y + step.y * static_cast<float>(i)
            };

            AddTile(pos, tileSize, sourceRectPixels);
        }
    }

    void TileLayer::BuildGrid(
        int columns,
        int rows,
        const Vector2& originLocalPosition,
        const Vector2& step,
        const Vector2& tileSize,
        const RectF& sourceRectPixels)
    {
        if (columns <= 0 || rows <= 0)
        {
            return;
        }

        for (int y = 0; y < rows; ++y)
        {
            for (int x = 0; x < columns; ++x)
            {
                const Vector2 pos = {
                    originLocalPosition.x + step.x * static_cast<float>(x),
                    originLocalPosition.y + step.y * static_cast<float>(y)
                };

                AddTile(pos, tileSize, sourceRectPixels);
            }
        }
    }

    Color TileLayer::MultiplyColor(const Color& a, const Color& b)
    {
        return Color{
            a.r * b.r,
            a.g * b.g,
            a.b * b.b,
            a.a * b.a
        };
    }

    bool buki::TileLayer::TryGetWorldBounds(OrientedBox& out) const
    {
        if (m_Entity == nullptr || m_Tiles.empty())
            return false;

        const Transform& t = m_Entity->Tm();
        const Vector2 scale = t.GetScale();
        const Vector2 absScale = scale.GetAbs();

        float minX = FLT_MAX, minY = FLT_MAX, maxX = -FLT_MAX, maxY = -FLT_MAX;

        for (const TileDrawData& tile : m_Tiles)
        {
            const Vector2 local = m_LayerOffset + tile.localPosition;
            const Vector2 center = t.GetPosition() + Vector2{ local.x * scale.x, local.y * scale.y };
            const Vector2 base = (tile.size.x > 0.0f && tile.size.y > 0.0f) ? tile.size : m_DefaultTileSize;
            const float halfW = base.x * absScale.x * 0.5f;
            const float halfH = base.y * absScale.y * 0.5f;

            minX = std::min(minX, center.x - halfW);
            maxX = std::max(maxX, center.x + halfW);
            minY = std::min(minY, center.y - halfH);
            maxY = std::max(maxY, center.y + halfH);
        }

        out.center = Vector2{ (minX + maxX) * 0.5f, (minY + maxY) * 0.5f };
        out.halfSize = Vector2{ (maxX - minX) * 0.5f, (maxY - minY) * 0.5f };
        out.rotation = 0.0f;
        return true;
    }
}