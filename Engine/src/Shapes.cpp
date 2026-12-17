#include "Shapes.h"

#include "box2d.h"
#include "Engine.h"
#include "Entity.h"
#include "RigidBody.h"

#include <algorithm>

namespace
{
    bool ResolveBody(buki::Entity* entity, b2BodyId& outBody)
    {
        if (entity == nullptr)
        {
            return false;
        }

        buki::RigidBody* rigidBody = entity->GetComponent<buki::RigidBody>();

        if (rigidBody == nullptr)
        {
            return false;
        }

        const buki::BodyId id = rigidBody->GetBodyId();
        outBody = b2BodyId{ id.index1, id.world0, id.generation };
        return b2Body_IsValid(outBody);
    }

    b2ShapeDef MakeShapeDef(const buki::ShapePhysicsParams& params, buki::Entity* entity)
    {
        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density = params.density;
        shapeDef.material.friction = params.friction;
        shapeDef.material.restitution = params.restitution;
        shapeDef.enableContactEvents = true;
        shapeDef.userData = entity;
        shapeDef.isSensor = params.isSensor;
        return shapeDef;
    }
}

void buki::Shapes::Initialize()
{
    if (m_Entity == nullptr)
    {
        return;
    }

    if (m_Entity->HasPhysics())
    {
        m_Entity->RequestPhysicsRebuild();
        return;
    }

    if (m_Entity->GetComponent<RigidBody>() != nullptr)
    {
        m_Entity->ActivatePhysics();
    }
}

void buki::Shapes::Refresh()
{
    if (m_Entity == nullptr || !m_Entity->HasPhysics())
    {
        return;
    }

    if (BuildPhysicsKey() != m_BuiltKey)
    {
        m_Entity->RequestPhysicsRebuild();
    }
}

void buki::Shapes::SetShapeId(ShapeId id)
{
    const bool sameId = shapeId.world0 == id.world0 && shapeId.index1 == id.index1 && shapeId.generation == id.generation;
    const bool zeroId = shapeId.world0 == 0.0f && shapeId.index1 == 0.0f && shapeId.generation == 0.0f;
    if (!sameId || zeroId) 
    { 
        shapeId = id; 
        physicGen++; 
    }
}

std::vector<float> buki::Shapes::BuildPhysicsKey() const
{
    const Vector2 scale = GetEntityScale();

    std::vector<float> key = { scale.x, scale.y };
    AppendPhysicsKey(key);
    return key;
}

buki::Vector2 buki::Shapes::GetEntityScale() const
{
    return m_Entity->Tm().GetScale();
}

buki::Vector2 buki::Shapes::GetAbsScale() const
{
    return GetEntityScale().GetAbs();
}

float buki::Shapes::GetUniformScale() const
{
    const Vector2 scale = GetAbsScale();
    return std::max(scale.x, scale.y);
}

buki::Vector2 buki::Shapes::ToLocalOffset(const Vector2& offset) const
{
    const Vector2 scale = GetEntityScale();
    return Vector2{ offset.x * scale.x, offset.y * scale.y };
}

buki::Vector2 buki::Shapes::ToWorldCenter(const Vector2& offset) const
{
    const Transform& transform = m_Entity->Tm();
    const Vector2 local = ToLocalOffset(offset);
    const Rot rotation = transform.GetRotation();

    return transform.GetPosition() + Vector2{ rotation.c * local.x - rotation.s * local.y, rotation.s * local.x + rotation.c * local.y };
}

void buki::Shapes::OnShapeCreated(ShapeId id)
{
    SetShapeId(id);
    m_BuiltKey = BuildPhysicsKey();
    Physics().Listen(m_Entity);
}

bool buki::Shapes::CreateBoxShape(const Vector2& halfSize, const Vector2& localCenter, const ShapePhysicsParams& params)
{
    b2BodyId bodyId;

    if (!ResolveBody(m_Entity, bodyId))
    {
        Log().LogError("Cannot create box shape: the entity has no valid physics body.");
        return false;
    }

    const b2ShapeDef shapeDef = MakeShapeDef(params, m_Entity);
    const b2Polygon box = b2MakeOffsetBox(halfSize.x, halfSize.y, b2Vec2{ localCenter.x, localCenter.y }, b2Rot{ 1.0f, 0.0f });
    const b2ShapeId created = b2CreatePolygonShape(bodyId, &shapeDef, &box);

    if (!b2Shape_IsValid(created))
    {
        Log().LogError("Box shape creation failed.");
        return false;
    }

    OnShapeCreated(ShapeId{ created.index1, created.world0, created.generation });
    return true;
}

bool buki::Shapes::CreateCircleShape(float radius, const Vector2& localCenter, const ShapePhysicsParams& params)
{
    b2BodyId bodyId;

    if (!ResolveBody(m_Entity, bodyId))
    {
        Log().LogError("Cannot create circle shape: the entity has no valid physics body.");
        return false;
    }

    const b2ShapeDef shapeDef = MakeShapeDef(params, m_Entity);

    b2Circle circle;
    circle.center = b2Vec2{ localCenter.x, localCenter.y };
    circle.radius = radius;

    const b2ShapeId created = b2CreateCircleShape(bodyId, &shapeDef, &circle);

    if (!b2Shape_IsValid(created))
    {
        Log().LogError("Circle shape creation failed.");
        return false;
    }

    OnShapeCreated(ShapeId{ created.index1, created.world0, created.generation });
    return true;
}

bool buki::Shapes::CreatePolygonShape(const std::vector<Vector2>& localPoints, const ShapePhysicsParams& params)
{
    b2BodyId bodyId;

    if (!ResolveBody(m_Entity, bodyId))
    {
        Log().LogError("Cannot create polygon shape: the entity has no valid physics body.");
        return false;
    }

    std::vector<b2Vec2> points;
    points.reserve(localPoints.size());

    for (const Vector2& point : localPoints)
    {
        points.push_back(b2Vec2{ point.x, point.y });
    }

    const b2Hull hull = b2ComputeHull(points.data(), static_cast<int>(points.size()));

    if (hull.count < 3)
    {
        Log().LogError("Cannot create polygon shape: hull generation failed.");
        return false;
    }

    const b2Polygon polygon = b2MakePolygon(&hull, 0.0f);
    const b2ShapeDef shapeDef = MakeShapeDef(params, m_Entity);
    const b2ShapeId created = b2CreatePolygonShape(bodyId, &shapeDef, &polygon);

    if (!b2Shape_IsValid(created))
    {
        Log().LogError("Polygon shape creation failed.");
        return false;
    }

    OnShapeCreated(ShapeId{ created.index1, created.world0, created.generation });
    return true;
}