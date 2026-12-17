#pragma once
#include "Entity.h"
#include "RigidBody.h"
#include "Engine.h"
#include "BukiContainers.h"
#include "Shapes.h"
#include "Sprite.h"
#include "Text.h"

#include "nlohmann/json.hpp"

using json = nlohmann::json;
buki::Entity::Entity()
	: Entity("new Entity")
{
}

buki::Entity::Entity(std::string _name)
	: m_Name(_name)
{
	transform = MakeScope<Transform>();
}

void buki::Entity::RegisterComponent(Component* component, const type_info* type)
{
	if (component == nullptr || m_ComponentByType.find(type) != m_ComponentByType.end())
	{
		return;
	}

	m_ComponentByType.emplace(type, component);
	m_Components.push_back(component);
	if (IDrawable* drawable = dynamic_cast<IDrawable*>(component))
	{
		m_Drawable.push_back(drawable);
	}

	if (IUpdatable* updatable = dynamic_cast<IUpdatable*>(component))
	{
		m_Updatable.push_back(updatable);
	}

	if (IFixedUpdatable* fixedUpdatable = dynamic_cast<IFixedUpdatable*>(component))
	{
		m_FixedUpdatable.push_back(fixedUpdatable);
	}
}

void buki::Entity::RefreshDirtyComponents()
{
	if (!m_HasDirtyComponents)
	{
		return;
	}

	m_HasDirtyComponents = false;

	const std::vector<Component*> components = GetComponents();

	for (Component* component : components)
	{
		if (component != nullptr)
		{
			component->RefreshIfDirty();
		}
	}

	if (m_RebuildPhysics)
	{
		m_RebuildPhysics = false;

		if (m_Physics)
		{
			RigidBody* rigidBody = GetComponent<RigidBody>();

			Vector2 velocity{ 0.0f, 0.0f };
			float angularVelocity = 0.0f;
			bool awake = true;

			if (rigidBody != nullptr)
			{
				velocity = rigidBody->GetVelocity();
				angularVelocity = rigidBody->GetAngularVelocity();
				awake = rigidBody->IsAwake();
			}

			DeactivatePhysics();
			ActivatePhysics();

			if (rigidBody != nullptr)
			{
				rigidBody->SetVelocity(velocity);
				rigidBody->SetAngularVelocity(angularVelocity);
				rigidBody->SetAwake(awake);
			}
		}
	}
}

void buki::Entity::RequestPhysicsRebuild()
{
	if (!m_Physics)
	{
		return;
	}

	m_RebuildPhysics = true;
	m_HasDirtyComponents = true;
}

void buki::Entity::SetScale(const Vector2& scale)
{
	transform->SetScale(scale);
	RequestPhysicsRebuild();
}

void buki::Entity::SyncPhysicsTransform()
{
	if (!m_Physics)
	{
		return;
	}

	RigidBody* rigidBody = GetComponent<RigidBody>();

	if (rigidBody == nullptr)
	{
		return;
	}

	Engine::Get().Physics().SetBodyTransform(rigidBody->GetBodyId(), transform->GetPosition(), transform->GetRotation());
}

std::vector<buki::OrientedBox> buki::Entity::GetBounds() const
{
	std::vector<OrientedBox> boxes;

	for (Component* component : m_Components)
	{
		OrientedBox box;

		if (component != nullptr && component->TryGetWorldBounds(box))
		{
			boxes.push_back(box);
		}
	}

	if (boxes.empty())
	{
		OrientedBox fallback;
		fallback.center = transform->GetPosition();
		fallback.halfSize = Vector2{ 0.25f, 0.25f };
		fallback.rotation = transform->GetRotation().GetRadians();
		boxes.push_back(fallback);
	}

	return boxes;
}

bool buki::Entity::ContainsPoint(const Vector2& point) const
{
	for (const OrientedBox& box : GetBounds())
	{
		if (box.Contains(point))
		{
			return true;
		}
	}

	return false;
}

void buki::Entity::Start()
{
	const std::vector<Component*> components = m_Components;

	for (Component* component : components)
	{
		if (component != nullptr)
		{
			component->Start();
		}
	}
}

std::vector<buki::Component*> buki::Entity::GetComponents() const
{
	return m_Components;
}

bool buki::Entity::AddComponentByTypeName(const std::string& name)
{
	if (name.empty())
	{
		return false;
	}
	if (HasComponent(name))
	{
		return false;
	}

	Component* cmp = ComponentFactory::CreateCmp(this, name, json{});

	if (cmp == nullptr)
	{
		return false;
	}

	RegisterComponent(cmp, &typeid(*cmp)); // no-op if the factory already registered it
	cmp->Set();
	return true;
}

void buki::Entity::Draw(float alpha)
{
	if (!enabled) return;
	for (auto& drawable : m_Drawable) {
		drawable->Draw(alpha);
	}
}

void buki::Entity::FixedUpdate(float dt)
{
	if (!enabled) return;
	for (auto c : m_FixedUpdatable)
	{
		c->FixedUpdate(dt);
	}
}

void buki::Entity::Update(float dt)
{
	if (!enabled) return;
	for (auto c : m_Updatable)
	{
		c->Update(dt);
	}
}

void buki::Entity::Destroy()
{
	DeactivatePhysics();

	for (auto it = m_Components.rbegin(); it != m_Components.rend(); ++it)
	{
		Component* component = *it;

		if (component != nullptr)
		{
			component->Destroy();
			delete component;
		}
	}

	m_Components.clear();
	m_ComponentByType.clear();
	m_Drawable.clear();
	m_Updatable.clear();
	m_FixedUpdatable.clear();

	transform.reset();
}

buki::Transform& buki::Entity::Tm() const
{
	return *transform;
}

void buki::Entity::ActivatePhysics()
{
	if (m_PhysicsActivationBlocked || m_Physics)
	{
		return;
	}

	RigidBody* rigidBody = GetComponent<RigidBody>();

	if (rigidBody == nullptr)
	{
		rigidBody = AddComponent<RigidBody>();
	}

	if (rigidBody == nullptr)
	{
		Engine::Get().Log().LogError("Could not add a RigidBody to entity: " + m_Name);
		return;
	}

	const BodyId bodyId = Engine::Get().Physics().CreatePhysicsBody(this);

	if (!Engine::Get().Physics().IsBodyValid(bodyId))
	{
		Engine::Get().Log().LogError("Could not create a physics body for entity: " + m_Name);
		return;
	}

	rigidBody->SetBodyId(bodyId);

	// Track ownership immediately, even if the entity has no shapes.
	m_Physics = true;

	const std::vector<Shapes*> shapes = GetAllComponentsOfType<Shapes>();

	if (shapes.empty())
	{
		Engine::Get().Log().LogMessage("Entity " + m_Name + " has an active physics body without shapes.");
		return;
	}

	try
	{
		for (Shapes* shape : shapes)
		{
			if (shape != nullptr)
			{
				shape->SetPhysics();
			}
		}
	}
	catch (...)
	{
		DeactivatePhysics();
		throw;
	}
}

void buki::Entity::DeactivatePhysics()
{
	if (!m_Physics)
	{
		return;
	}

	RigidBody* rigidBody = GetComponent<RigidBody>();

	if (rigidBody != nullptr)
	{
		Engine::Get().Physics().DestroyPhysicsBody(rigidBody->GetBodyId());
		rigidBody->SetBodyId(BodyId{});
	}

	const std::vector<Shapes*> shapes = GetAllComponentsOfType<Shapes>();

	for (Shapes* shape : shapes)
	{
		if (shape != nullptr)
		{
			shape->SetShapeId({});
		}
	}

	m_Physics = false;
}

json buki::Entity::Serialize() const
{
	json doc;
	auto& t = Tm();
	doc["position"]["x"] = t.GetPosition().x;
	doc["position"]["y"] = t.GetPosition().y;
	doc["rotation"] = t.GetRotation().GetRadians();
	doc["scale"]["x"] = t.GetScale().x;
	doc["scale"]["y"] = t.GetScale().y;

	doc["z"] = zAxis;
	doc["layer"] = layer;
	doc["physics"] = m_Physics;
	doc["enable"] = enabled;

	for (const auto& [typeInfo, component] : m_ComponentByType)
	{
		std::string typeName = buki::ComponentFactory::GetTypeName(*typeInfo);
		if (!typeName.empty() && component != nullptr)
		{
			doc["components"][typeName] = component->Serialize();
		}
	}

	return doc;
}

void buki::Entity::Deserialize(json _doc)
{
	m_SceneFolder.clear();

	Vector2 position{ 0.0f, 0.0f };
	Vector2 scale{ 1.0f, 1.0f };
	float rotation = 0.0f;



	if (_doc.contains("position"))
	{
		position.x = _doc["position"].value("x", 0.0f);
		position.y = _doc["position"].value("y", 0.0f);
	}

	rotation = _doc.value("rotation", 0.0f);

	if (_doc.contains("scale"))
	{
		scale.x = _doc["scale"].value("x", 1.0f);
		scale.y = _doc["scale"].value("y", 1.0f);
	}
	Rot r = Rot();
	r.SetRadians(rotation);
	transform->UpdateState(position, r, scale);

	zAxis = _doc.value("z", 0);
	layer = _doc.value("layer", std::string{});
	enabled = _doc.value("enable", true);
	m_Physics = false;

	if (_doc.contains("components") && _doc["components"].is_object())
	{
		for (auto& componentData : _doc["components"].items())
		{
			const std::string& typeName = componentData.key();
			const json& componentJson = componentData.value();

			Component* component = ComponentFactory::CreateCmp(this, typeName, componentJson);
			if (component == nullptr)
			{
				Engine::Get().Log().LogMessage("Unknown component type during deserialize: " + typeName);
			}
		}
	}
}

void buki::Entity::Set(EntityInitializationMode mode)
{
	struct PhysicsActivationScope
	{
		bool& blocked;
		bool previousValue;

		PhysicsActivationScope(bool& value, bool blockPhysics)
			: blocked(value),
			previousValue(value)
		{
			blocked = previousValue || blockPhysics;
		}

		~PhysicsActivationScope()
		{
			blocked = previousValue;
		}
	};

	const bool previewMode = mode == EntityInitializationMode::Preview;
	if (previewMode)
	{
		m_PhysicsActivationBlocked = true;
	}
	PhysicsActivationScope physicsScope(m_PhysicsActivationBlocked, previewMode);

	// Snapshot so a component added during initialization does not change the traversal.
	const std::vector<Component*> components = m_Components;

	for (Component* component : components)
	{
		if (component != nullptr)
		{
			component->Set();
		}
	}
}

bool buki::Entity::CanRemoveComponent(const std::string& typeName) const
{
	if (typeName.empty())
	{
		return false;
	}

	// Optional protected components
	if (typeName == "Transform")
	{
		return false;
	}

	return true;
}

bool buki::Entity::HasComponent(std::string name)
{
	for (std::pair<const type_info*, Component*> cmp : m_ComponentByType)
	{
		std::string cmpTypeName = buki::ComponentFactory::GetTypeName(*cmp.first);

		if (cmpTypeName == name)
		{
			return true;
		}
	}

	return false;
}

buki::Component* buki::Entity::GetComponentByTypeName(const std::string& typeName)
{
	for (auto& [type, component] : m_ComponentByType)
	{
		if (component == nullptr)
			continue;

		std::string current = ComponentFactory::GetTypeName(*type);
		if (current.empty())
			current = type->name();

		if (current == typeName)
			return component;
	}

	return nullptr;
}

bool buki::Entity::RemoveComponentByTypeName(const std::string& typeName)
{
	if (!CanRemoveComponent(typeName))
	{
		return false;
	}

	Component* target = nullptr;
	const std::type_info* targetType = nullptr;

	for (auto it = m_ComponentByType.begin(); it != m_ComponentByType.end(); ++it)
	{
		if (it->second == nullptr)
		{
			continue;
		}

		const std::string registeredName = ComponentFactory::GetTypeName(*it->first);
		if (registeredName == typeName)
		{
			target = it->second;
			targetType = it->first;
			break;
		}
	}

	if (target == nullptr || targetType == nullptr)
	{
		return false;
	}

	const bool hadPhysics = m_Physics;
	if (hadPhysics)
	{
		DeactivatePhysics();
	}

	if (dynamic_cast<IDrawable*>(target))
	{
		m_Drawable.erase(std::remove(m_Drawable.begin(), m_Drawable.end(), dynamic_cast<IDrawable*>(target)), m_Drawable.end());
	}
	if (dynamic_cast<IUpdatable*>(target))
	{
		m_Updatable.erase(std::remove(m_Updatable.begin(), m_Updatable.end(), dynamic_cast<IUpdatable*>(target)), m_Updatable.end());
	}
	if (dynamic_cast<IFixedUpdatable*>(target))
	{
		m_FixedUpdatable.erase(std::remove(m_FixedUpdatable.begin(), m_FixedUpdatable.end(), dynamic_cast<IFixedUpdatable*>(target)), m_FixedUpdatable.end());
	}

	target->Destroy();
	delete target;

	m_ComponentByType.erase(targetType);
	m_Components.erase(std::remove(m_Components.begin(), m_Components.end(), target), m_Components.end());

	if (hadPhysics && GetComponent<RigidBody>() != nullptr)
	{
		ActivatePhysics();
	}

	return true;
}