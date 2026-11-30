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
                BUKI_PROP_FLOAT_RANGE_GROUPED("zoom", CameraComponent, zoom, 0.05f, 32.0f, 0.01f, "Camera"),
            };

            return properties;
        }

    private:
        static std::vector<CameraComponent*>& Registry();
    };
}