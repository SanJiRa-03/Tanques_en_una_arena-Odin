#include "Components/ColliderComponent.h"
#include "Core/Actor.h"     // GetOwner().GetWorldPosition()
#include "Core/Collision.h" // Las cuentas de colision viven alli, en un solo sitio.

namespace Engine
{
    ColliderComponent::ColliderComponent(Actor& InOwner, float InRadius)
        : Component(InOwner)
        , Shape(ColliderShape::Circle)
        , Radius(InRadius)
    {
    }

    ColliderComponent::ColliderComponent(Actor& InOwner, const Vector2& InSize)
        : Component(InOwner)
        , Shape(ColliderShape::Box)
        , HalfSize(InSize / 2.0f) // Guardamos la MITAD: es lo que usan las formulas.
    {
    }

    ColliderShape ColliderComponent::GetShape() const
    {
        return Shape;
    }

    float ColliderComponent::GetRadius() const
    {
        return Radius;
    }

    const Vector2& ColliderComponent::GetHalfSize() const
    {
        return HalfSize;
    }

    Vector2 ColliderComponent::GetCenter() const
    {
        return GetOwner().GetWorldPosition();
    }

    bool ColliderComponent::Overlaps(const ColliderComponent& Other) const
    {
        const bool bThisIsCircle = (Shape == ColliderShape::Circle);
        const bool bOtherIsCircle = (Other.Shape == ColliderShape::Circle);

        if (bThisIsCircle && bOtherIsCircle)
        {
            return CirclesOverlap(GetCenter(), Radius, Other.GetCenter(), Other.Radius);
        }
        if (bThisIsCircle && !bOtherIsCircle)
        {
            return CircleOverlapsBox(GetCenter(), Radius, Other.GetCenter(), Other.HalfSize);
        }
        if (!bThisIsCircle && bOtherIsCircle)
        {
            return CircleOverlapsBox(Other.GetCenter(), Other.Radius, GetCenter(), HalfSize);
        }

        // Caja contra caja: en este juego las paredes nunca se mueven, asi que no hace falta.
        return false;
    }
}
