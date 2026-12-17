#include "Actors/PlayerController.h"
#include "Actors/Arena.h"
#include "Actors/Tank.h"
#include "Core/InputManager.h"
#include "Core/Net/NetBuffer.h"
#include "Core/Net/NetDriver.h"
#include "Core/Net/NetProtocol.h"
#include "Game/GameRules.h"

namespace Engine
{
    // Las referencias miembro deben inicializarse en la lista de inicializacion. La clase base
    // Actor se construye primero, con el nombre fijo "PlayerController".
    PlayerController::PlayerController(Tank& InTank, const Arena& InArena, NetDriver& InDriver, float InSpeed)
        : Actor("PlayerController")
        , ControlledTank(InTank)
        , GameArena(InArena)
        , Driver(InDriver)
        , Speed(InSpeed)
    {
    }

    void PlayerController::OnTick(float DeltaTime)
    {
        // Un tanque caido no se mueve ni dispara hasta que el servidor lo hace reaparecer.
        if (ControlledTank.IsDead())
        {
            return;
        }

        UpdateMovement(DeltaTime);
        UpdateFiring(DeltaTime);
    }

    void PlayerController::SetFiringEnabled(bool bEnabled)
    {
        bCanFire = bEnabled;
    }

    void PlayerController::UpdateMovement(float DeltaTime)
    {
        // Referencia constante al singleton (sin copiarlo): solo vamos a consultar teclas.
        const InputManager& Input = InputManager::Instance();

        Vector2 Direction{ 0.0f, 0.0f };

        // IsKeyHeld (mantenida): el movimiento continuo ocurre TODOS los frames de la pulsacion.
        // El eje Y de pantalla crece hacia abajo.
        if (Input.IsKeyHeld(sf::Keyboard::Key::W) || Input.IsKeyHeld(sf::Keyboard::Key::Up))
        {
            Direction.Y -= 1.0f;
        }
        if (Input.IsKeyHeld(sf::Keyboard::Key::S) || Input.IsKeyHeld(sf::Keyboard::Key::Down))
        {
            Direction.Y += 1.0f;
        }
        if (Input.IsKeyHeld(sf::Keyboard::Key::A) || Input.IsKeyHeld(sf::Keyboard::Key::Left))
        {
            Direction.X -= 1.0f;
        }
        if (Input.IsKeyHeld(sf::Keyboard::Key::D) || Input.IsKeyHeld(sf::Keyboard::Key::Right))
        {
            Direction.X += 1.0f;
        }

        if (Direction.LengthSquared() == 0.0f)
        {
            return; // Quieto: ni nos movemos ni cambiamos el apuntado.
        }

        // Normalizar: sin esto, en diagonal (1,1) iriamos ~1.41 veces mas rapido.
        const Vector2 MoveDirection = Direction.Normalized();

        // desplazamiento = direccion * velocidad * tiempo del frame (no depende de los FPS).
        const Vector2 Desired = ControlledTank.GetTransform().GetPosition() + MoveDirection * Speed * DeltaTime;

        // La arena nos saca de cualquier pared en la que nos hayamos metido.
        ControlledTank.GetTransform().SetPosition(GameArena.ResolveCircle(Desired, GameRules::TankRadius));

        // El canon mira hacia donde vamos: es la direccion en la que dispararemos.
        ControlledTank.SetAimDirection(MoveDirection);
    }

    void PlayerController::UpdateFiring(float DeltaTime)
    {
        if (FireCooldown > 0.0f)
        {
            FireCooldown -= DeltaTime;
        }

        // IsKeyJustPressed: un disparo por PULSACION, no uno por frame mientras se mantiene.
        if (!bCanFire || FireCooldown > 0.0f || !InputManager::Instance().IsKeyJustPressed(sf::Keyboard::Key::Space))
        {
            return;
        }

        // El cliente NO crea la bala: solo PIDE disparar. El servidor valida (cadencia, vida,
        // municion) y, si acepta, crea la bala y avisa a todos con SpawnProjectile.
        const Vector2& Aim = ControlledTank.GetAimDirection();

        NetWriter Writer;
        Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::Fire));
        Writer.WriteFloat(Aim.X);
        Writer.WriteFloat(Aim.Y);
        Driver.SendReliable(AllConnections, Writer.Take()); // En el cliente, AllConnections = el servidor.

        FireCooldown = GameRules::ClientFireCooldown;
    }
}
