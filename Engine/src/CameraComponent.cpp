#include "CameraComponent.h"

#include "Engine.h"
#include "Entity.h"

#include <algorithm>

std::vector<buki::CameraComponent*>& buki::CameraComponent::Registry()
{
    static std::vector<CameraComponent*> registry;
    return registry;
}

buki::CameraComponent::CameraComponent(Entity* entity) : Component(entity)
{}

buki::CameraComponent::~CameraComponent()
{
    Destroy();
}

void buki::CameraComponent::Set()
{
    std::vector<CameraComponent*>& registry = Registry();

    if (std::find(registry.begin(), registry.end(), this) == registry.end())
    {
        registry.push_back(this);
    }
}

void buki::CameraComponent::Destroy()
{
    std::vector<CameraComponent*>& registry = Registry();
    registry.erase(std::remove(registry.begin(), registry.end(), this), registry.end());
}

buki::CameraComponent* buki::CameraComponent::FindActive()
{
    if (!Engine::Get().HasWorld())
    {
        return nullptr;
    }

    const std::vector<Entity*>& entities = Engine::Get().World().GetEntitiesInWorld();
    CameraComponent* best = nullptr;

    for (CameraComponent* candidate : Registry())
    {
        Entity* owner = candidate->GetEntity();

        if (!candidate->isMain || owner == nullptr || !owner->IsEnabled())
        {
            continue;
        }

        // Cached prefab templates also call Set(); only cameras in the live world count.
        if (std::find(entities.begin(), entities.end(), owner) == entities.end())
        {
            continue;
        }

        if (best == nullptr || candidate->priority > best->priority)
        {
            best = candidate;
        }
    }

    return best;
}

bool buki::CameraComponent::ApplyActiveCamera(Camera2D& camera)
{
    CameraComponent* active = FindActive();

    if (active == nullptr)
    {
        return false;
    }

    const Vector2 position = active->GetEntity()->Tm().GetPosition();
    camera.position = { position.x, position.y };
    camera.zoom = std::max(active->zoom, 0.01f);
    return true;
}