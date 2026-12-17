#include "Core/GameMode.h"
#include "Actors/Character.h"
#include "Actors/PlayerController.h"
#include "Core/Net/NetBuffer.h"
#include "Core/Net/NetDriver.h"
#include "Core/Net/NetProtocol.h"
#include "Core/Scene.h"

#include <array>
#include <cstdio>
#include <memory>
#include <string>

namespace Engine
{
    // Todo lo del namespace anonimo es PRIVADO de este .cpp (nadie mas puede usarlo).
    namespace
    {
        constexpr float CharacterRadius = 40.0f;
        constexpr float PlayerSpeed = 200.0f;

        // Un color por jugador, segun su id. Como depende solo del id, todos los clientes ven
        // el mismo color para el mismo jugador.
        const std::array<sf::Color, 5> PlayerColors = {
            sf::Color::Green, sf::Color::Blue, sf::Color::Yellow, sf::Color::Cyan, sf::Color::Magenta
        };

        // Funciones auxiliares que construyen los mensajes del protocolo (ver NetProtocol.h).
#ifdef SERVER
        ByteBuffer MakeWelcomeMessage(std::uint32_t PlayerId)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::Welcome));
            Writer.WriteU32(PlayerId);
            return Writer.Take();
        }

        ByteBuffer MakeSpawnMessage(std::uint32_t NetId, const Vector2& Position)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::SpawnActor));
            Writer.WriteU32(NetId);
            Writer.WriteFloat(Position.X);
            Writer.WriteFloat(Position.Y);
            return Writer.Take();
        }

        ByteBuffer MakeDestroyMessage(std::uint32_t NetId)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::DestroyActor));
            Writer.WriteU32(NetId);
            return Writer.Take();
        }

		ByteBuffer MakePlayerFiredMessage(std::uint32_t PlayerId)
		{
			NetWriter Writer;
			Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::PlayerFired));
			Writer.WriteU32(PlayerId);
			return Writer.Take();
		}
#endif
    }

    GameMode::GameMode(Scene& InScene, NetDriver& InNetDriver)
        : GameScene(InScene)
        , Driver(InNetDriver)
    {
    }

    void GameMode::HandleNetEvent(const NetEvent& Event)
    {
#ifdef SERVER
        switch (Event.Type)
        {
        case NetEventType::Connected:
            OnClientConnected(Event.ConnectionId);
            break;
        case NetEventType::Disconnected:
            OnClientDisconnected(Event.ConnectionId);
            break;
        case NetEventType::MessageReceived: 
        {
            NetReader Reader(Event.Payload);
			std::uint8_t MessageType = 0;
            if (!Reader.ReadU8(MessageType))
            {
				//Si no se pudo leer el tipo de mensaje, lo ignoramos.
                break;
            }
            if (MessageType == static_cast<std::uint8_t>(NetMessageType::Fire))
            {
                std::printf("[Server] Jugador %u dispara un proyectil\n", static_cast<unsigned>(Event.ConnectionId));
                
                Driver.SendReliable(AllConnections, MakePlayerFiredMessage(Event.ConnectionId));
            }
            
            break;
        }
        
        default:
            break; // El servidor no recibe mas mensajes fiables de momento (A excepción del Fire añadido).
        }
#endif

#ifdef CLIENT
        switch (Event.Type)
        {
        case NetEventType::Connected:
            std::printf("[Client] Conectado al servidor. Esperando Welcome...\n");
            break;
        case NetEventType::ConnectionFailed:
            std::printf("[Client] No se pudo conectar con el servidor.\n");
            break;
        case NetEventType::Disconnected:
            std::printf("[Client] Se perdio la conexion con el servidor.\n");
            break;
        case NetEventType::MessageReceived:
        {
            NetReader Reader(Event.Payload);
            std::uint8_t MessageType = 0;
            if (!Reader.ReadU8(MessageType))
            {
                break;
            }

            if (MessageType == static_cast<std::uint8_t>(NetMessageType::Welcome))
            {
                OnWelcome(Reader);
            }
            else if (MessageType == static_cast<std::uint8_t>(NetMessageType::SpawnActor))
            {
                OnSpawnActor(Reader);
            }
            else if (MessageType == static_cast<std::uint8_t>(NetMessageType::DestroyActor))
            {
                OnDestroyActor(Reader);
            }
            else if (MessageType == static_cast<std::uint8_t>(NetMessageType::PlayerFired))
            {
                OnPlayerFired(Reader);
            }
            break;
        }
        }
#endif
    }

    // =========================================================================================
    //  SERVIDOR
    // =========================================================================================
#ifdef SERVER
    void GameMode::OnClientConnected(std::uint32_t ConnectionId)
    {
        // El id de la conexion es tambien el NetId del personaje y el PlayerId del jugador.
        // Cada jugador aparece en un sitio distinto para no solaparse (hasta 4 huecos, luego se repite).
        const float SpawnX = 150.0f + 150.0f * static_cast<float>((ConnectionId - 1) % 4);
        const Vector2 SpawnPosition{ SpawnX, 450.0f };

        // En el servidor TODOS los actores son Authority: lo que el servidor dice, es lo cierto.
        SpawnCharacter(ConnectionId, SpawnPosition, NetRole::Authority);

        // 1) Le decimos al nuevo jugador quien es.
        Driver.SendReliable(ConnectionId, MakeWelcomeMessage(ConnectionId));

        // 2) Le contamos los personajes que YA existian (incluido el suyo, que acabamos de crear).
        for (const std::pair<const std::uint32_t, Character*>& Entry : Characters)
        {
            Driver.SendReliable(ConnectionId, MakeSpawnMessage(Entry.first, Entry.second->GetTransform().GetPosition()));
        }

        // 3) Avisamos a los DEMAS jugadores de que ha llegado uno nuevo (al nuevo ya se lo hemos contado en el paso 2).
        for (const std::pair<const std::uint32_t, Character*>& Entry : Characters)
        {
            if (Entry.first != ConnectionId)
            {
                Driver.SendReliable(Entry.first, MakeSpawnMessage(ConnectionId, SpawnPosition));
            }
        }

        std::printf("[Server] Jugador %u entra en la partida (%zu en total)\n", static_cast<unsigned>(ConnectionId), Characters.size());
    }

    void GameMode::OnClientDisconnected(std::uint32_t ConnectionId)
    {
        DestroyCharacter(ConnectionId);
        Driver.SendReliable(AllConnections, MakeDestroyMessage(ConnectionId));
        std::printf("[Server] Jugador %u sale de la partida (%zu restantes)\n", static_cast<unsigned>(ConnectionId), Characters.size());
    }
#endif

    // =========================================================================================
    //  CLIENTE
    // =========================================================================================
#ifdef CLIENT
    void GameMode::OnWelcome(NetReader& Reader)
    {
        std::uint32_t PlayerId = 0;
        if (!Reader.ReadU32(PlayerId))
        {
            return;
        }

        Driver.SetLocalPlayerId(PlayerId);
        std::printf("[Client] Welcome: soy el jugador %u\n", static_cast<unsigned>(PlayerId));
    }

    void GameMode::OnSpawnActor(NetReader& Reader)
    {
        std::uint32_t NetId = 0;
        Vector2 Position;
        if (!Reader.ReadU32(NetId) || !Reader.ReadFloat(Position.X) || !Reader.ReadFloat(Position.Y))
        {
            return; //Si falla algo, lo ignoro.
        }

        // Idempotente: si ya existe, se ignora. Defensa tipica en red: un mensaje que puede
        // repetirse no debe crear dos copias del mismo actor.
        if (Characters.find(NetId) != Characters.end())
        {
            return;
        }

        if (NetId == Driver.GetLocalPlayerId())
        {
            // Mi personaje. AutonomousProxy: lo muevo YO (PlayerController) y el servidor se limita a seguirme.
            Character* LocalCharacter = SpawnCharacter(NetId, Position, NetRole::AutonomousProxy);
            GameScene.GetRoot().AddChild(std::make_unique<PlayerController>(*LocalCharacter, PlayerSpeed, Driver));
        }
        else
        {
            // Personaje de otro jugador. SimulatedProxy: solo reproduce lo que el servidor dice.
            SpawnCharacter(NetId, Position, NetRole::SimulatedProxy);
        }

        std::printf("[Client] Spawn del actor %u\n", static_cast<unsigned>(NetId));
    }

    void GameMode::OnDestroyActor(NetReader& Reader)
    {
        std::uint32_t NetId = 0;
        if (!Reader.ReadU32(NetId))
        {
            return;
        }

        // Nunca destruimos NUESTRO personaje por orden de la red: el PlayerController guarda una
        // referencia a el y quedaria colgando.
        if (NetId == Driver.GetLocalPlayerId())
        {
            return;
        }

        DestroyCharacter(NetId);
        std::printf("[Client] Destruido el actor %u\n", static_cast<unsigned>(NetId));
    }

    void GameMode::OnPlayerFired(NetReader& Reader)
    {
        std::uint32_t PlayerId = 0;
        if (!Reader.ReadU32(PlayerId))
        {
            return;
        }
        
        std::printf("[Client] El jugador %u ha disparado un proyectil\n", static_cast<unsigned>(PlayerId));
    }
#endif

    // =========================================================================================
    //  COMUN
    // =========================================================================================

    Character* GameMode::SpawnCharacter(std::uint32_t NetId, const Vector2& Position, NetRole Role)
    {
        const sf::Color& Color = PlayerColors[(NetId - 1) % PlayerColors.size()];
        std::unique_ptr<Character> NewCharacter = std::make_unique<Character>("Player" + std::to_string(NetId), CharacterRadius, Color);

        NewCharacter->SetNetId(NetId);
        NewCharacter->SetNetRole(Role);
        NewCharacter->GetTransform().SetPosition(Position);
        NewCharacter->SetReplicatedPosition(Position); // Punto de partida de la interpolacion.

        Character* RawPointer = GameScene.GetRoot().AddChild(std::move(NewCharacter));
        Characters[NetId] = RawPointer;
        Driver.RegisterReplicatedActor(*RawPointer);
        return RawPointer;
    }

    void GameMode::DestroyCharacter(std::uint32_t NetId)
    {
        std::unordered_map<std::uint32_t, Character*>::iterator Found = Characters.find(NetId);
        if (Found == Characters.end())
        {
            return;
        }

        // Primero se DESREGISTRA y luego se destruye: el NetDriver no debe quedarse con un puntero colgante.
        Driver.UnregisterReplicatedActor(NetId);
        GameScene.GetRoot().RemoveChild(Found->second);
        Characters.erase(Found);
    }
}
