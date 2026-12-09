#include "Components/TransformComponent.h"

namespace Engine
{
    Transform& TransformComponent::GetTransform()
    {
        return LocalTransform;
    }

    // Version const: se elige automaticamente cuando el TransformComponent es const.
    const Transform& TransformComponent::GetTransform() const
    {
        return LocalTransform;
    }
}
