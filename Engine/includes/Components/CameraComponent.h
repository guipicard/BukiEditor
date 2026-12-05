#pragma once

#include "Component.h"
#include "PropertyInfo.h"
#include "Graphics/Camera2D.h"

#include <vector>

namespace buki
{
    class CameraComponent final : public Component
    {
    public:
        explicit CameraComponent(Entity* entity);
        ~CameraComponent() override;

        void Set() override;
        void Destroy() override;

        static CameraComponent* FindActive();
        static bool ApplyActiveCamera(Camera2D& camera);

        bool isMain = true;
        int priority = 0;
        float zoom = 1.0f;

        const std::vector<PropertyInfo>& GetProperties() const override
        {
            static std::vector<PropertyInfo> properties =
            {
                BUKI_PROP_BOOL_GROUPED("main", CameraComponent, isMain, "Camera"),
                BUKI_PROP_INT_GROUPED("priority", CameraComponent, priority, "Camera"),
                buki::PropertyInfo{ { { "zoom", offsetof(CameraComponent, zoom), "zoom" } }, buki::PropertyType::Float, "Camera", 0.01f, 0.0f, 0.01f, true, false },
            };

            return properties;
        }

    private:
        static std::vector<CameraComponent*>& Registry();
    };
}