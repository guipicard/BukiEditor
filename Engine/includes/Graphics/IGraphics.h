#pragma once

#include <string>
#include <cstdint>

#include "Memory.h"
#include "BukiContainers.h"
#include "Graphics/Camera2D.h"
#include "glm/glm.hpp"
#include "Graphics/Font2D.h"

namespace buki
{
	class IPlatform;
	struct Texture2D;

	enum class LineThicknessSpace
	{
		ScreenPixels,
		WorldUnits
	};

	struct LineStyle
	{
		float thickness = 1.0f;
		LineThicknessSpace space = LineThicknessSpace::ScreenPixels;
	};

	class IGraphics
	{
	public:
		virtual ~IGraphics() = default;

		virtual bool Initialize(IPlatform& platform) = 0;
		virtual void Shutdown() = 0;

		virtual void BeginFrame() = 0;
		virtual void EndFrame() = 0;
		virtual void Resize(int width, int height) = 0;

		virtual void PresentScene() = 0;

		virtual void DrawQuad(
			const Camera2D& camera,
			const glm::vec2& worldPositionMeters,
			float widthMeters,
			float heightMeters,
			float rotationRadians,
			const UVRect& uvRect,
			const Color& color = {}) = 0;

		virtual std::uint32_t CreateTextureRGBA8(const void* pixels, int width, int height) = 0;
		virtual void DestroyTexture(std::uint32_t textureId) = 0;

		// Line Shapes
		virtual void DrawTexturedQuad(
			std::uint32_t textureId,
			const Camera2D& camera,
			const glm::vec2& worldPositionMeters,
			float widthMeters,
			float heightMeters,
			float rotationRadians,
			const UVRect& uvRect,
			const Color& color = {}) = 0;

		virtual void DrawLine(
			const Vector2& a,
			const Vector2& b,
			const Color& color,
			const LineStyle& lineStyle = {}) = 0;

		virtual void DrawRectOutline(
			const Vector2& center,
			const Vector2& size,
			float rotationRadians,
			const Color& color,
			const LineStyle& lineStyle = {}) = 0;

		virtual void DrawCircleOutline(
			const Vector2& center,
			float radius,
			const Color& color,
			float rotationRadians = 0.0f,
			const LineStyle& lineStyle = {}) = 0;

		virtual void DrawPolygonOutline(
			const Vector2& center,
			float radius,
			float rotationRadians,
			const Color& color,
			int segments,
			const LineStyle& lineStyle = {}) = 0;

		// Filled Shapes 
		virtual void FillRect(const Vector2& center, const Vector2& size, float rotationRadians, const Color& color) = 0;
		virtual void FillCircle(const Vector2& center, float radius, const Color& color) = 0;
		virtual void FillPolygon(const Vector2& center, float radius, float rotationRadians, const Color& color, int segments) = 0;

		virtual std::vector<glm::vec2> GetPolygonPoints(glm::vec2 center, float radius, float rotationRadians, int segments, bool renderFill) = 0;

		virtual void SetCameraPosition(float x, float y) = 0;
		virtual void ResetCamera() = 0;

		virtual void DrawSprite(
			const Texture2D& texture,
			const Camera2D& camera,
			const glm::vec2& worldPositionMeters,
			float widthMeters,
			float heightMeters,
			const RectF& sourceRectPixels,
			float rotationRadians,
			bool flipX = false,
			bool flipY = false,
			const Color& color = {}) = 0;

		virtual void DrawSprite(
			std::uint32_t textureId,
			float textureWidthPixels,
			float textureHeightPixels,
			const Camera2D& camera,
			const glm::vec2& worldPositionMeters,
			float widthMeters,
			float heightMeters,
			const RectF& sourceRectPixels,
			float rotationRadians,
			bool flipX = false,
			bool flipY = false,
			const Color& color = {}) = 0;

		virtual void DrawSprite(
			const Texture2D& texture,
			const RectF& worldRectMeters,
			const RectF& sourceRectPixels,
			float rotationRadians,
			bool flipX = false,
			bool flipY = false) = 0;

		virtual void DrawSprite(
			const Texture2D& texture,
			const RectF& worldRectMeters,
			const RectF& sourceRectPixels,
			float rotationRadians,
			bool flipX = false,
			bool flipY = false,
			const Color& color = {}) = 0;

		virtual Font2D CreateFontFromFile(const std::string& path, int fontSize) = 0;
		virtual void DestroyFont(Font2D& font) = 0;

		virtual void DrawTextToCamera(
			const Font2D& font,
			const std::string& text,
			const Camera2D& camera,
			const glm::vec2& worldPositionMeters,
			const Color& color = {},
			bool centerX = false,
			bool centerY = false,
			bool centerVisuallyY = false) = 0;

		virtual Vector2 MeasureText(
			const Font2D& font,
			const std::string& text) const = 0;

		virtual void SetLogicalResolution(int width, int height, bool keepAspect) = 0;
		virtual glm::vec2 WindowToLogical(const glm::vec2& windowPixels) const = 0;
	};
}
