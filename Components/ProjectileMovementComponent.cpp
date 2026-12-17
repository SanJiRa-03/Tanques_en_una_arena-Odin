#include "Components/ProjectileMovementComponent.h"
#include "Actors/Arena.h"
#include "Core/Actor.h"
#include "Game/GameRules.h"

namespace Engine
{
    ProjectileMovementComponent::ProjectileMovementComponent(Actor& InOwner, const Arena& InArena, const Vector2& InVelocity, float InRadius)
        : Component(InOwner)
        , GameArena(InArena)
        , Velocity(InVelocity)
        , Radius(InRadius)
    {
    }

    void ProjectileMovementComponent::Tick(float DeltaTime)
    {
        // Seguridad extra: solo la autoridad (servidor) mueve las balas.
        if (bExpired || GetOwner().GetNetRole() != NetRole::Authority)
        {
            return;
        }

        // Caducidad por tiempo (por si una bala quedara atrapada rebotando).
        TimeAlive += DeltaTime;
        if (TimeAlive >= GameRules::ProjectileLifetime)
        {
            bExpired = true;
            return;
        }

        // 1) Avanzar: posicion += velocidad * tiempo (independiente de los FPS).
        Vector2 Position = GetOwner().GetTransform().GetPosition();
        Position += Velocity * DeltaTime;

        // 2) Si ha tocado una pared, la arena la saca de la pared y refleja la velocidad.
        if (GameArena.BounceCircle(Position, Velocity, Radius))
        {
            ++BounceCount;
            if (BounceCount > GameRules::ProjectileMaxBounces)
            {
                bExpired = true; // Ya ha rebotado todo lo permitido.
            }
        }

        GetOwner().GetTransform().SetPosition(Position);
    }

    int ProjectileMovementComponent::GetBounceCount() const
    {
        return BounceCount;
    }

    bool ProjectileMovementComponent::IsExpired() const
    {
        return bExpired;
    }
}
