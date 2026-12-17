#pragma once
#include <string>
#include <map>
#include <vector>
#include "IFixedUpdatable.h"
#include "IUpdatable.h"
#include "IDrawable.h"
#include "Subject.h"
#include "PhysicsService.h"
#include "ComponentFactory.h"
#include "Memory.h"
#include "ComponentRegistration.h"

#include "Component.h"
#include "nlohmann/json.hpp"

using json = nlohmann::json;

namespace buki
{
	enum class EntityInitializationMode
	{
		Runtime,
		Preview
	};
	class Entity final
	{
	public:
		virtual ~Entity() = default;
		Entity();
		Entity(std::string _name);
		virtual void Start();
		void Draw(float alpha);
		void FixedUpdate(float dt);
		void Update(float dt);
		void Destroy();

		Transform& Tm() const;
		std::string GetName() { return m_Name; }
		inline void SetName(std::string name) { m_Name = name; }

		void ActivatePhysics();
		void DeactivatePhysics();
		inline bool HasPhysics() const { return m_Physics; }
		inline int GetZ() const { return zAxis; }
		inline void SetZ(const int _z) { zAxis = _z; }
		inline std::string GetLayer() const { return layer; }
		inline void SetLayer(const std::string _layer) { layer = _layer; }

		void Enable() { enabled = true; }
		void Disable() { enabled = false; }
		void SetEnable(bool _enabled) { enabled = _enabled; }
		bool IsEnabled() const { return enabled; }

		json Serialize() const;
		void Deserialize(json _doc);
		void Set(EntityInitializationMode mode = EntityInitializationMode::Runtime);

		void NotifyComponentDirty() { m_HasDirtyComponents = true; }
		void RefreshDirtyComponents();
		void RequestPhysicsRebuild();
		void SetScale(const Vector2& scale);

		void SyncPhysicsTransform();

		const std::string& GetSceneFolder() const { return m_SceneFolder; }

		std::vector<OrientedBox> GetBounds() const;
		bool ContainsPoint(const Vector2& point) const;

		template<typename T>
		T* AddComponent()
		{
			if (T* existing = GetComponent<T>())
			{
				return existing;
			}

			T* cmp = new T(this);
			RegisterComponent(cmp, &typeid(T));
			return cmp;
		}

		template<typename T>
		T* GetComponent()
		{
			const type_info* type = &typeid(T);
			auto it = m_ComponentByType.find(type);
			if (it != m_ComponentByType.end())
			{
				return dynamic_cast<T*>(it->second);
			}
			return nullptr;
		}
		template<typename T>
		T* GetComponentOfType()
		{
			const type_info* type = &typeid(T);
			for (std::pair<const type_info*, Component*> cmp : m_ComponentByType)
			{
				if (dynamic_cast<T*>(cmp.second) && type != cmp.first)
				{
					return dynamic_cast<T*>(cmp.second);
				}
			}
			return nullptr;
		}
		template<typename T>
		std::vector<T*> GetAllComponentsOfType()
		{
			const type_info* type = &typeid(T);
			std::vector<T*> components;
			for (std::pair<const type_info*, Component*> cmp : m_ComponentByType)
			{
				if (dynamic_cast<T*>(cmp.second) && type != cmp.first)
				{
					components.push_back(dynamic_cast<T*>(cmp.second));
				}
			}
			return components;
		}
		template<typename T>
		bool HasComponent()
		{
			const type_info* type = &typeid(T);
			return m_ComponentByType.find(type) != m_ComponentByType.end();
		}

		bool HasComponent(std::string name);
		Component* GetComponentByTypeName(const std::string& typeName);
		std::map<const type_info*, Component*> GetComponentsByType() const { return m_ComponentByType; }
		std::vector<Component*> GetComponents() const;
		bool AddComponentByTypeName(const std::string& name);
		bool RemoveComponentByTypeName(const std::string& typeName);
		bool CanRemoveComponent(const std::string& typeName) const;
	private:
		std::string m_Name;

		Scope<Transform> transform;

		std::vector<Component*> m_Components;
		void RegisterComponent(Component* component, const type_info* type);

		std::map<const type_info*, Component*> m_ComponentByType;
		std::vector<IDrawable*> m_Drawable;
		std::vector<IUpdatable*> m_Updatable;
		std::vector<IFixedUpdatable*> m_FixedUpdatable;

		bool m_Physics = false;
		bool enabled = true;

		int zAxis = 0;
		std::string layer;

		bool m_PhysicsActivationBlocked = false;

		bool m_HasDirtyComponents = false;
		bool m_RebuildPhysics = false;

		friend struct WorldService;
		std::string m_SceneFolder;
		void SetSceneFolder(const std::string& path) { m_SceneFolder = path; }
	};
}
