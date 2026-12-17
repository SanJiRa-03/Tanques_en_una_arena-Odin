#include "Actors/Projectile.h"
#include "Components/CircleRenderComponent.h"
#include "Components/ColliderComponent.h"
#include "Components/ProjectileMovementComponent.h"
#include "Components/ReplicatedMovementComponent.h"
#include "Game/GameRules.h"

namespace Engine
{
    namespace
    {
        // Las balas van muy rapido: interpolamos mas deprisa que los tanques para que no se
        // queden "atrasadas" respecto a la posicion real del servidor.
        constexpr float ProjectileInterpolationSpeed = 30.0f;
    }

    Projectile::Projectile(std::uint32_t InOwnerId, const sf::Color& InColor)
        : Actor("Projectile")
        , OwnerId(InOwnerId)
    {
        AddComponent<CircleRenderComponent>(GameRules::ProjectileRadius, InColor);
        Collider = &AddComponent<ColliderComponent>(GameRules::ProjectileRadius);
        AddComponent<ReplicatedMovementComponent>(ProjectileInterpolationSpeed);
    }

    void Projectile::EnableServerMovement(const Arena& InArena, const Vector2& InVelocity)
    {
        Movement = &AddComponent<ProjectileMovementComponent>(InArena, InVelocity, GameRules::ProjectileRadius);
    }

    std::uint32_t Projectile::GetOwnerId() const
    {
        return OwnerId;
    }

    int Projectile::GetBounceCount() const
    {
        return (Movement != nullptr) ? Movement->GetBounceCount() : 0;
    }

    bool Projectile::IsExpired() const
    {
        return (Movement != nullptr) && Movement->IsExpired();
    }

    const ColliderComponent& Projectile::GetCollider() const
    {
        return *Collider;
    }
}
