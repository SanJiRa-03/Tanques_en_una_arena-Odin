#include "Actors/PlayerController.h"
#include "Actors/Character.h"
#include "Core/InputManager.h"
#include "Core/Net/NetDriver.h"
#include "Core/Net/NetBuffer.h"
#include "Core/Net/NetProtocol.h"

namespace Engine
{
    // Las referencias miembro (ControlledCharacter) deben inicializarse en la lista de
    // inicializacion. La clase base Actor se construye primero, con el nombre fijo "PlayerController".
    PlayerController::PlayerController(Character& InCharacter, float InSpeed, NetDriver& InNetDriver)
        : Actor("PlayerController")
        , ControlledCharacter(InCharacter)
        , Speed(InSpeed)
        , Driver(InNetDriver)
    {
    }

    void PlayerController::OnTick(float DeltaTime)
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
        if (Input.IsKeyJustPressed(sf::Keyboard::Key::Space))
        {
            //Enviamos el mensaje de ¡Fire!:
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::Fire));            
            Driver.SendReliable(AllConnections, Writer.Take());
        }

        // desplazamiento = direccion * velocidad * tiempo del frame (asi no depende de los FPS).
        // Usa los operator* que definimos para Vector2 (vector * float).
        ControlledCharacter.GetTransform().Translate(Direction * Speed * DeltaTime);
    }
}
