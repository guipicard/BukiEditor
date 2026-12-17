#include "Polygon.h"

#include "Engine.h"
#include "Entity.h"
#include "RigidBody.h"
#include "PolygonGeometry.h"

#include <glm/vec2.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    constexpr int kMinSegments = 3;
    constexpr int kMaxPhysicsSegments = 8;
}

float buki::Polygon::GetScaledRadius() const
{
    if (!std::isfinite(def.radius) || def.radius <= 0.0f)
    {
        return 0.0f;
    }

    return def.radius * GetUniformScale();
}

// A polygon with a RigidBody is limited to what Box2D supports, in drawing as well as physics.
// The authored value is never modified.
int buki::Polygon::GetEffectiveSegments() const
{
    int segments = std::max(def.segments, kMinSegments);

    if (m_Entity->GetComponent<RigidBody>() != nullptr)
    {
        segments = std::min(segments, kMaxPhysicsSegments);
    }

    return segments;
}

void buki::Polygon::Draw(float /*alpha*/)
{
    const float radius = GetScaledRadius();

    if (radius <= 0.0f)
    {
        return;
    }

    const Vector2 center = ToWorldCenter(def.positionOffset);
    const float angle = m_Entity->Tm().GetRotation().GetRadians();
    const int segments = GetEffectiveSegments();

    if (def.fillDraw)
    {
        Graphics().FillPolygon(center, radius, angle, def.fillColor, segments);
    }

    if (def.shapeDraw)
    {
        const LineStyle lineStyle{ def.shapeThickness, LineThicknessSpace::ScreenPixels };
        Graphics().DrawPolygonOutline(center, radius, angle, def.shapeColor, segments, lineStyle);
    }
}

void buki::Polygon::SetPhysics()
{
    const float radius = GetScaledRadius();

    if (radius <= 0.0f)
    {
        Log().LogError("Polygon on entity " + m_Entity->GetName() + " needs a radius greater than 0, so no physics shape was created.");
        return;
    }

    if (def.segments > kMaxPhysicsSegments)
    {
        Log().LogWarning("Polygon on entity " + m_Entity->GetName() + " has " + std::to_string(def.segments) + " sides, but its physics shape is limited to 8.");
    }

    const std::vector<glm::vec2> vertices = MakeRegularPolygonVertices(radius, GetEffectiveSegments());
    const Vector2 center = ToLocalOffset(def.positionOffset);

    std::vector<Vector2> points;
    points.reserve(vertices.size());

    for (const glm::vec2& vertex : vertices)
    {
        points.emplace_back(vertex.x + center.x, vertex.y + center.y);
    }

    const ShapePhysicsParams params{ def.density, def.friction, def.restitution, def.isSensor };
    CreatePolygonShape(points, params);
}

void buki::Polygon::AppendPhysicsKey(std::vector<float>& key) const
{
    key.insert(key.end(), { def.radius, static_cast<float>(GetEffectiveSegments()), def.positionOffset.x, def.positionOffset.y, def.density, def.friction, def.restitution, def.isSensor ? 1.0f : 0.0f });
}

bool buki::Polygon::TryGetWorldBounds(OrientedBox& out) const
{
    const float radius = GetScaledRadius();

    if (radius <= 0.0f)
        return false;

    out.center = ToWorldCenter(def.positionOffset);
    out.halfSize = Vector2{ radius, radius };
    out.rotation = m_Entity->Tm().GetRotation().GetRadians();
    return true;
}