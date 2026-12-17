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
        //Si se mueve menos que esto en un frame lo tomo como quieto, para que el cañón no se mueva por los últimos pasitos de la interpolación.
        constexpr float MinAimMovementSquared = 0.25f;

        const sf::Color DeadColor(80, 80, 80); //Gris para cuando el tanque está caído o ha perdido.
    }

    Tank::Tank(std::string InName, const sf::Color& InColor)
        : Character(std::move(InName), GameRules::TankRadius, InColor) //Primero se construye la clase base.
        , BaseColor(InColor)
    {
        //El CircleRenderComponent ya lo añade Character, así que lo busco para poder cambiarle el color luego. GetComponent devuelve nullptr si no existe, pero aquí siempre existe.
        Body = GetComponent<CircleRenderComponent>();

        Collider = &AddComponent<ColliderComponent>(GameRules::TankRadius);
        Health = &AddComponent<HealthComponent>(GameRules::TankMaxHealth);

        //Los hijos los creo con std::make_unique y se los paso al árbol con AddChild, que me devuelve un puntero normal para usarlos.
        Turret = AddChild(std::make_unique<TankTurret>(GameRules::TankRadius));
        Bar = AddChild(std::make_unique<HealthBar>(GameRules::TankRadius));
    }

    void Tank::OnTick(float DeltaTime)
    {
        //Primero llamo a la interpolación de Character, que es la del proyecto base. Si no, al sobrescribir OnTick los tanques de los demás se quedarían quietos.
        Character::OnTick(DeltaTime);

        if (GetNetRole() != NetRole::SimulatedProxy)
        {
            return;
        }

        //Cuánto se ha movido desde el frame anterior. Si se ha movido, el cañón mira hacia allí.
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
        SetReplicatedPosition(NewPosition); //También es el punto de partida de la interpolación, como hacía SpawnCharacter en el GameMode del proyecto base.

        //El salto no cuenta como movimiento; si no, el cañón de un tanque ajeno giraría hacia donde ha reaparecido.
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
        Body->SetFillColor(Health->IsDead() ? DeadColor : BaseColor); //Para cambiar el color añadí SetFillColor a CircleRenderComponent.
    }

    void Tank::ShowAsDefeated()
    {
        Body->SetFillColor(DeadColor);
    }
}
