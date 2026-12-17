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
        //Por si acaso: solo el servidor mueve las balas, aunque este componente solo se le pone allí.
        if (bExpired || GetOwner().GetNetRole() != NetRole::Authority)
        {
            return;
        }

        //Si una bala se queda rebotando mucho tiempo la quito. Es un temporizador con DeltaTime.
        TimeAlive += DeltaTime;
        if (TimeAlive >= GameRules::ProjectileLifetime)
        {
            bExpired = true;
            return;
        }

        //1) Avanza: posición += velocidad * tiempo del frame, igual que el PlayerController mueve al jugador.
        Vector2 Position = GetOwner().GetTransform().GetPosition();
        Position += Velocity * DeltaTime;

        //2) Si toca una pared, la Arena la saca y le da la vuelta a la velocidad.
        if (GameArena.BounceCircle(Position, Velocity, Radius))
        {
            ++BounceCount;
            if (BounceCount > GameRules::ProjectileMaxBounces)
            {
                bExpired = true; //Ya ha rebotado todo lo que puede.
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
