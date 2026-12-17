#include "Components/ColliderComponent.h"
#include "Core/Actor.h" //Para GetOwner().GetWorldPosition().
#include "Core/Collision.h" //Las cuentas de colisión las tengo todas allí.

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
        , HalfSize(InSize / 2.0f) //Guardo la mitad, que es lo que usan las fórmulas de Collision.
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
        return GetOwner().GetWorldPosition(); //Posición de mundo y no local, porque las paredes son hijas de la Arena y su posición local es relativa a ella.
    }

    bool ColliderComponent::Overlaps(const ColliderComponent& Other) const
    {
        const bool bThisIsCircle = (Shape == ColliderShape::Circle);
        const bool bOtherIsCircle = (Other.Shape == ColliderShape::Circle);

        //Miro qué forma tiene cada uno para llamar a la función que toca. En el caso mixto paso siempre el círculo primero.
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

        //Caja contra caja. Como en este juego las paredes nunca se mueven, no hace falta.
        return false;
    }
}
