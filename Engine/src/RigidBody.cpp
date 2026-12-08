#pragma once
#include "RigidBody.h"

#include "Entity.h"
#include "ILogger.h"
#include "IWorld.h"
#include "Shapes.h"

void buki::RigidBody::FixedUpdate(float dt)
{
}

void buki::RigidBody::Start()
{
}

void buki::RigidBody::Destroy()
{
}

void buki::RigidBody::Set()
{
    if (m_Entity != nullptr && !m_Entity->HasPhysics())
    {
        m_Entity->ActivatePhysics();
    }
}

float buki::RigidBody::GetMass() const
{
    return Physics().GetMass(bodyId);
}

buki::Vector2 buki::RigidBody::GetVelocity() const
{
    return Physics().GetVelocity(m_Entity);
}

void buki::RigidBody::SetForce(Vector2 _force)
{
}

void buki::RigidBody::SetVelocity(const Vector2& velocity)
{
    Physics().SetVelocity(m_Entity, velocity);
}

void buki::RigidBody::SetAngularVelocity(float velocity)
{
    Physics().SetAngularVelocity(m_Entity, velocity);
}

float buki::RigidBody::GetAngularVelocity() const
{
    return Physics().GetAngularVelocity(m_Entity);
}

void buki::RigidBody::SetAwake(bool awake)
{
    Physics().SetAwake(bodyId, awake);
}

bool buki::RigidBody::IsAwake() const
{
    return Physics().IsAwake(bodyId);
}

void buki::RigidBody::Refresh() { m_Entity->RequestPhysicsRebuild(); }