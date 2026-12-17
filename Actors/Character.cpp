#include "Actors/Character.h"
#include "Components/CircleRenderComponent.h"
#include "Components/ReplicatedMovementComponent.h"

namespace Engine
{
    namespace
    {
        // Velocidad de la interpolacion de los personajes remotos (antes era una constexpr
        // local de Character::OnTick; ahora es el parametro del componente).
        constexpr float CharacterInterpolationSpeed = 15.0f;
    }

    Character::Character(std::string InName, float Radius, const sf::Color& Color)
        : Actor(std::move(InName))
    {
        AddComponent<CircleRenderComponent>(Radius, Color);
        AddComponent<ReplicatedMovementComponent>(CharacterInterpolationSpeed);
    }
}
