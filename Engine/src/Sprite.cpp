#pragma once
#include "Sprite.h"

#include "Engine.h"
#include "Entity.h"
#include "Shapes.h"
#include "Box.h"
#include "Circle.h"

#include <cstdlib>
#include <string>
#include <cctype>
#include <algorithm>
#include <cmath>

namespace buki
{
	Sprite::Sprite(Entity* entity)
		: Component(entity)
	{
	}

	void Sprite::Draw(float alpha)
	{
		if (m_Texture == nullptr || !m_Texture->IsValid())
		{
			return;
		}

		const auto& t = m_Entity->Tm();
		const Vector2 pos = t.GetPosition() + m_PositionOffset;
		const Vector2 scale = t.GetScale();
		const float width = m_ImageSize.x * std::abs(scale.x);
		const float height = m_ImageSize.y * std::abs(scale.y);
		const bool flipH = m_Flip.h != (scale.x < 0.0f);
		const bool flipV = m_Flip.v != (scale.y < 0.0f);

		RectF source = m_SourceRectPixels;
		if (!m_UseSourceRect)
		{
			source = RectF{
				0.0f,
				0.0f,
				static_cast<float>(m_Texture->width),
				static_cast<float>(m_Texture->height)
			};
		}

		Graphics().DrawSprite(
			*m_Texture,
			Camera(),
			glm::vec2{ pos.x, pos.y },
			width,
			height,
			source,
			t.GetRotation().GetRadians(),
			flipH,
			flipV,
			m_Color
		);
	}

	void Sprite::Set() { ReloadTexture(); }

	void Sprite::Refresh() { ReloadTexture(); }

	void Sprite::ReloadTexture()
	{
		m_Texture = nullptr;

		if (!m_Path.empty())
		{
			std::string deCap = m_Path;
			std::transform(deCap.begin(), deCap.end(), deCap.begin(), ::tolower);
			m_Texture = Textures().Load(m_Path, deCap.find("deployment"));
		}
		if (m_ImageSize == Vector2())
		{
			m_ImageSize = { (float)m_Texture->width, (float)m_Texture->width };
		}
	}

	void Sprite::SetPath(const std::string& path)
	{
		if (m_Path == path)
		{
			return;
		}

		m_Path = path;
		MarkDirty();
	}

	void Sprite::SetImageSize(Vector2 value)
	{
		m_ImageSize = value; 
	}

	bool buki::Sprite::TryGetWorldBounds(OrientedBox& out) const
	{
		if (m_Entity == nullptr || m_ImageSize.x <= 0.0f || m_ImageSize.y <= 0.0f)
			return false;

		const Transform& t = m_Entity->Tm();
		const Vector2 scale = t.GetScale();

		out.center = t.GetPosition() + Vector2{ m_PositionOffset.x * scale.x, m_PositionOffset.y * scale.y };
		out.halfSize = Vector2{ m_ImageSize.x * std::fabs(scale.x) * 0.5f, m_ImageSize.y * std::fabs(scale.y) * 0.5f };
		out.rotation = t.GetRotation().GetRadians();
		return true;
	}
}