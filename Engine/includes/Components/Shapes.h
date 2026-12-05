#pragma once

#include "Component.h"
#include "IDrawable.h"
#include "PhysicsDefs.h"

#include <cstdint>
#include <vector>

namespace buki
{
	struct ShapeId
	{
		int32_t index1;
		uint16_t world0;
		uint16_t generation;
	};

	struct ShapePhysicsParams
	{
		float density = 1.0f;
		float friction = 0.6f;
		float restitution = 0.0f;
		bool isSensor = false;
	};

	struct Shapes : public Component, public IDrawable
	{
		explicit Shapes(Entity* entity) : Component(entity) {}
		~Shapes() override = default;

		virtual void SetPhysics() = 0;

		void Initialize() override;
		void Refresh() override;

		void SetShapeId(ShapeId id);
		ShapeId GetShapeId() const { return shapeId; }

	protected:
		// Append every value that changes the Box2D shape. A change here triggers a physics rebuild.
		virtual void AppendPhysicsKey(std::vector<float>& key) const = 0;

		Vector2 GetEntityScale() const;
		Vector2 GetAbsScale() const;
		float GetUniformScale() const;
		Vector2 ToLocalOffset(const Vector2& offset) const;
		Vector2 ToWorldCenter(const Vector2& offset) const;

		bool CreateBoxShape(const Vector2& halfSize, const Vector2& localCenter, const ShapePhysicsParams& params);
		bool CreateCircleShape(float radius, const Vector2& localCenter, const ShapePhysicsParams& params);
		bool CreatePolygonShape(const std::vector<Vector2>& localPoints, const ShapePhysicsParams& params);

		ShapeId shapeId = ShapeId();
		int physicGen = 0;

	private:
		std::vector<float> BuildPhysicsKey() const;
		void OnShapeCreated(ShapeId id);

		std::vector<float> m_BuiltKey;
	};
}