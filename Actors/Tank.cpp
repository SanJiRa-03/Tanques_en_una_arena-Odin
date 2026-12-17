#include "Actors/Tank.h"
#include "Actors/HealthBar.h"
#include "Actors/TankTurret.h"
#include "Components/CircleRenderComponent.h"
#include "Components/ColliderComponent.h"
#include "Components/HealthComponent.h"
#include "Game/GameRules.h"

#include <memory>

namespace Engine
{
    namespace
    {
        // Por debajo de este movimiento por frame consideramos que el tanque esta quieto (y no
        // giramos el canon por culpa de la ultima correccion minima de la interpolacion).
        constexpr float MinAimMovementSquared = 0.25f;

        const sf::Color DeadColor(80, 80, 80);
    }

    Tank::Tank(std::string InName, const sf::Color& InColor)
        : Character(std::move(InName), GameRules::TankRadius, InColor) // Primero la base.
        , BaseColor(InColor)
    {
        // Character ya ha anadido el CircleRenderComponent: lo buscamos para poder cambiarle
        // el color mas tarde. GetComponent<T> devuelve nullptr si no existe (aqui siempre existe).
        Body = GetComponent<CircleRenderComponent>();

        Collider = &AddComponent<ColliderComponent>(GameRules::TankRadius);
        Health = &AddComponent<HealthComponent>(GameRules::TankMaxHealth);

        // Hijos: se crean con make_unique y se CEDEN al arbol (std::move dentro de AddChild).
        Turret = AddChild(std::make_unique<TankTurret>(GameRules::TankRadius));
        Bar = AddChild(std::make_unique<HealthBar>(GameRules::TankRadius));
    }

    void Tank::OnTick(float /*DeltaTime*/)
    {
        if (GetNetRole() != NetRole::SimulatedProxy)
        {
            return;
        }

        // Cuanto se ha movido desde el frame anterior. Si se mueve, el canon mira hacia alli.
        const Vector2& CurrentPosition = GetTransform().GetPosition();
        const Vector2 Movement = CurrentPosition - LastPosition;
        const bool bCanCompare = bHasLastPosition;
        LastPosition = CurrentPosition;
        bHasLastPosition = true;

        if (bCanCompare && Movement.LengthSquared() > MinAimMovementSquared)
        {
            SetAimDirection(Movement.Normalized());
        }
    }

    void Tank::TeleportTo(const Vector2& NewPosition, const Vector2& LookAt)
    {
        GetTransform().SetPosition(NewPosition);
        SetReplicatedPosition(NewPosition);

        // El salto no cuenta como "movimiento": si no, un tanque remoto giraria el canon hacia el.
        LastPosition = NewPosition;
        bHasLastPosition = true;

        const Vector2 ToTarget = LookAt - NewPosition;
        if (ToTarget.LengthSquared() > 0.0f)
        {
            SetAimDirection(ToTarget.Normalized());
        }
    }

    void Tank::SetAimDirection(const Vector2& NewDirection)
    {
        AimDirection = NewDirection;
        Turret->PointAt(AimDirection);
    }

    const Vector2& Tank::GetAimDirection() const
    {
        return AimDirection;
    }

    HealthComponent& Tank::GetHealth()
    {
        return *Health;
    }

    const HealthComponent& Tank::GetHealth() const
    {
        return *Health;
    }

    bool Tank::IsDead() const
    {
        return Health->IsDead();
    }

    const ColliderComponent& Tank::GetCollider() const
    {
        return *Collider;
    }

    void Tank::RefreshHealthVisuals()
    {
        Bar->SetRatio(Health->GetHealthRatio());
        Body->SetFillColor(Health->IsDead() ? DeadColor : BaseColor);
    }

    void Tank::ShowAsDefeated()
    {
        Body->SetFillColor(DeadColor);
    }
}
