#include "Actors/Wall.h"
#include "Components/ColliderComponent.h"
#include "Components/RectangleRenderComponent.h"

namespace Engine
{
    Wall::Wall(std::string InName, const Vector2& InSize, const sf::Color& InColor)
        : Actor(std::move(InName))
    {
        AddComponent<RectangleRenderComponent>(InSize, InColor);

        // AddComponent devuelve una REFERENCIA; "&" toma su direccion para guardarla.
        Collider = &AddComponent<ColliderComponent>(InSize);
    }

    const ColliderComponent& Wall::GetCollider() const
    {
        return *Collider;
    }
}
