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
    // Las referencias miembro (ControlledCharacter) deben inicializarse en la lista de
    // inicializacion. La clase base Actor se construye primero, con el nombre fijo "PlayerController".
    //[CAMBIO TANQUES] Ahora las referencias que hay que inicializar aquí son ControlledTank, GameArena y Driver.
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
        //[CAMBIO TANQUES] Si el tanque está caído no se mueve ni dispara hasta que el servidor lo hace reaparecer.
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

        // Llaves: inicializa X e Y (Vector2 es un agregado).
        Vector2 Direction{ 0.0f, 0.0f };

        // Las teclas se consultan con "Held" (mantenida) y no "JustPressed": el movimiento
        // continuo debe ocurrir TODOS los frames mientras se mantiene pulsada.
        // "||" = O logico: acepta WASD o las flechas. El eje Y de pantalla crece hacia abajo.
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

        //[CAMBIO TANQUES] Si no se pulsa nada no me muevo ni cambio el apuntado, así el cañón se queda mirando a donde iba.
        if (Direction.LengthSquared() == 0.0f)
        {
            return;
        }

        //[CAMBIO TANQUES] Normalizo la dirección porque si no en diagonal (1, 1) el tanque iría casi 1,41 veces más rápido.
        const Vector2 MoveDirection = Direction.Normalized();

        // desplazamiento = direccion * velocidad * tiempo del frame (asi no depende de los FPS).
        // Usa los operator* que definimos para Vector2 (vector * float).
        //[CAMBIO TANQUES] En vez de Translate calculo primero a dónde quiero ir, porque antes de moverme tengo que mirar las paredes.
        const Vector2 Desired = ControlledTank.GetTransform().GetPosition() + MoveDirection * Speed * DeltaTime;

        //[CAMBIO TANQUES] La Arena me saca de la pared si me he metido en una. El servidor hace la misma comprobación al validar el ServerMove, así que los dos coinciden.
        ControlledTank.GetTransform().SetPosition(GameArena.ResolveCircle(Desired, GameRules::TankRadius));

        //[CAMBIO TANQUES] El cañón mira hacia donde me muevo, que es hacia donde voy a disparar.
        ControlledTank.SetAimDirection(MoveDirection);
    }

    //[CAMBIO TANQUES] Disparar. Aquí no se crea la bala, solo se le pide al servidor.
    void PlayerController::UpdateFiring(float DeltaTime)
    {
        if (FireCooldown > 0.0f)
        {
            FireCooldown -= DeltaTime;
        }

        //IsKeyJustPressed y no IsKeyHeld, para que sea un disparo por pulsación y no uno por frame.
        if (!bCanFire || FireCooldown > 0.0f || !InputManager::Instance().IsKeyJustPressed(sf::Keyboard::Key::Space))
        {
            return;
        }

        //El cliente no crea la bala, solo pide disparar. El servidor comprueba la cadencia, la vida y las balas y, si está todo bien, la crea y se lo dice a todos con SpawnProjectile.
        const Vector2& Aim = ControlledTank.GetAimDirection();

        //Escribo el mensaje campo a campo con NetWriter: el tipo (u8) y luego la dirección (dos floats), en el mismo orden que puse en NetProtocol.h.
        NetWriter Writer;
        Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::Fire));
        Writer.WriteFloat(Aim.X);
        Writer.WriteFloat(Aim.Y);
        Driver.SendReliable(AllConnections, Writer.Take()); //Por TCP porque un disparo no se puede perder. En el cliente AllConnections es el servidor.

        FireCooldown = GameRules::ClientFireCooldown;
    }
}
