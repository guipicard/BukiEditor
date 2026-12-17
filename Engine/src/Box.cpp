#include "Box.h"

#include "Engine.h"
#include "Entity.h"

buki::Vector2 buki::Box::GetScaledSize() const
{
    const Vector2 scale = GetAbsScale();
    return Vector2{ def.size.x * scale.x, def.size.y * scale.y };
}

void buki::Box::Draw(float /*alpha*/)
{
    const Vector2 size = GetScaledSize();

    if (size.x <= 0.0f || size.y <= 0.0f)
    {
        return;
    }

    const Vector2 center = ToWorldCenter(def.positionOffset);
    const float angle = m_Entity->Tm().GetRotation().GetRadians();

    if (def.fillDraw)
    {
        Graphics().FillRect(center, size, angle, def.fillColor);
    }

    if (def.shapeDraw)
    {
        const LineStyle lineStyle{ def.shapeThickness, LineThicknessSpace::ScreenPixels };
        Graphics().DrawRectOutline(center, size, angle, def.shapeColor, lineStyle);
    }
}

void buki::Box::SetPhysics()
{
    const Vector2 size = GetScaledSize();

    if (size.x <= 0.0f || size.y <= 0.0f)
    {
        Log().LogWarning("Box on entity " + m_Entity->GetName() + " has no size, so no physics shape was created.");
        return;
    }

    const ShapePhysicsParams params{ def.density, def.friction, def.restitution, def.isSensor };
    CreateBoxShape(Vector2{ size.x * 0.5f, size.y * 0.5f }, ToLocalOffset(def.positionOffset), params);
}

void buki::Box::AppendPhysicsKey(std::vector<float>& key) const
{
    // def.filter is left out until it is applied in SetPhysics.
    key.insert(key.end(), { def.size.x, def.size.y, def.positionOffset.x, def.positionOffset.y, def.density, def.friction, def.restitution, def.isSensor ? 1.0f : 0.0f });
}

bool buki::Box::TryGetWorldBounds(OrientedBox& out) const
{
    const Vector2 size = GetScaledSize();

    if (size.x <= 0.0f || size.y <= 0.0f)
        return false;

    out.center = ToWorldCenter(def.positionOffset);
    out.halfSize = Vector2{ size.x * 0.5f, size.y * 0.5f };
    out.rotation = m_Entity->Tm().GetRotation().GetRadians();
    return true;
}