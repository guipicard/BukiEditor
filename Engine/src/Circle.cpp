#include "Circle.h"

#include "Engine.h"
#include "Entity.h"

#include <cmath>

float buki::Circle::GetScaledRadius() const
{
    if (!std::isfinite(def.radius) || def.radius <= 0.0f)
    {
        return 0.0f;
    }

    return def.radius * GetUniformScale();
}

void buki::Circle::Draw(float /*alpha*/)
{
    const float radius = GetScaledRadius();

    if (radius <= 0.0f)
    {
        return;
    }

    const Vector2 center = ToWorldCenter(def.positionOffset);
    const float rotation = m_Entity->Tm().GetRotation().GetRadians();

    if (def.fillDraw)
    {
        Graphics().FillCircle(center, radius, def.fillColor);
    }

    if (def.shapeDraw)
    {
        const LineStyle lineStyle{ def.shapeThickness, LineThicknessSpace::ScreenPixels };
        Graphics().DrawCircleOutline(center, radius, def.shapeColor, rotation, lineStyle);
    }
}

void buki::Circle::SetPhysics()
{
    const float radius = GetScaledRadius();

    if (radius <= 0.0f)
    {
        Log().LogWarning("Circle on entity " + m_Entity->GetName() + " has no radius, so no physics shape was created.");
        return;
    }

    const ShapePhysicsParams params{ def.density, def.friction, def.restitution, def.isSensor };
    CreateCircleShape(radius, ToLocalOffset(def.positionOffset), params);
}

void buki::Circle::AppendPhysicsKey(std::vector<float>& key) const
{
    key.insert(key.end(), { def.radius, def.positionOffset.x, def.positionOffset.y, def.density, def.friction, def.restitution, def.isSensor ? 1.0f : 0.0f });
}

bool buki::Circle::TryGetWorldBounds(OrientedBox& out) const
{
    const float radius = GetScaledRadius();

    if (radius <= 0.0f)
        return false;

    out.center = ToWorldCenter(def.positionOffset);
    out.halfSize = Vector2{ radius, radius };
    out.rotation = m_Entity->Tm().GetRotation().GetRadians();
    return true;
}