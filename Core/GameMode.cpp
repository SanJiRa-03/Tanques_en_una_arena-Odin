#include "Core/GameMode.h"
#include "Actors/Arena.h"
#include "Actors/Crown.h"
#include "Actors/Hud.h"
#include "Actors/PlayerController.h"
#include "Actors/Projectile.h"
#include "Actors/Tank.h"
#include "Components/ColliderComponent.h"
#include "Components/HealthComponent.h"
#include "Core/Net/NetBuffer.h"
#include "Core/Net/NetDriver.h"
#include "Core/Net/NetProtocol.h"
#include "Core/Scene.h"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>

#include <array>
#include <cmath> //std::isfinite
#include <cstdio>
#include <limits> //std::numeric_limits
#include <memory>
#include <string>
#include <vector>

namespace Engine
{
    // Todo lo del namespace anonimo es PRIVADO de este .cpp (nadie mas puede usarlo).
    namespace
    {
        // Un color por jugador, segun su id. Como depende solo del id, todos los clientes ven
        // el mismo color para el mismo jugador.
        //[CAMBIO TANQUES] Las balas también son del color de su dueño. Aclaré el azul (80, 140, 255) porque el azul puro casi no se veía en el fondo negro.
        const std::array<sf::Color, 5> PlayerColors = {
            sf::Color::Green, sf::Color(80, 140, 255), sf::Color::Yellow, sf::Color::Cyan, sf::Color::Magenta
        };

        //[CAMBIO TANQUES] Saqué el color a una función porque ahora lo usan los tanques y las balas.
        const sf::Color& GetPlayerColor(std::uint32_t PlayerId)
        {
            return PlayerColors[(PlayerId - 1) % PlayerColors.size()];
        }

#ifdef SERVER
        //[CAMBIO TANQUES] La dirección del disparo tiene que ser casi unitaria. Lo miro al cuadrado como en las colisiones: 0.9^2 = 0.81 y 1.1^2 = 1.21.
        constexpr float MinAimLengthSquared = 0.81f;
        constexpr float MaxAimLengthSquared = 1.21f;

        //[CAMBIO TANQUES] Hueco entre el tanque y la bala al salir, para que no nazca tocando a su propio tanque.
        constexpr float MuzzleGap = 2.0f;

        // Funciones auxiliares que construyen los mensajes del protocolo (ver NetProtocol.h).
        //[CAMBIO TANQUES] Añadí una por cada mensaje nuevo con el mismo patrón: primero el tipo (u8) y luego los campos en el orden de NetProtocol.h.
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

        //[CAMBIO TANQUES] SpawnProjectile lleva también el OwnerId porque el cliente necesita saber de quién es la bala para pintarla de su color.
        ByteBuffer MakeSpawnProjectileMessage(std::uint32_t NetId, std::uint32_t OwnerId, const Vector2& Position)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::SpawnProjectile));
            Writer.WriteU32(NetId);
            Writer.WriteU32(OwnerId);
            Writer.WriteFloat(Position.X);
            Writer.WriteFloat(Position.Y);
            return Writer.Take();
        }

        ByteBuffer MakeHealthChangedMessage(std::uint32_t PlayerId, std::uint8_t Health)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::HealthChanged));
            Writer.WriteU32(PlayerId);
            Writer.WriteU8(Health); //La vida máxima es 3, cabe de sobra en 1 byte.
            return Writer.Take();
        }

        ByteBuffer MakeScoreChangedMessage(std::uint32_t PlayerId, std::uint16_t Score)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::ScoreChanged));
            Writer.WriteU32(PlayerId);
            Writer.WriteU16(Score);
            return Writer.Take();
        }

        ByteBuffer MakeKingChangedMessage(std::uint32_t KingId)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::KingChanged));
            Writer.WriteU32(KingId);
            return Writer.Take();
        }

        ByteBuffer MakePlayerRespawnMessage(std::uint32_t PlayerId, const Vector2& Position)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::PlayerRespawn));
            Writer.WriteU32(PlayerId);
            Writer.WriteFloat(Position.X);
            Writer.WriteFloat(Position.Y);
            return Writer.Take();
        }

        ByteBuffer MakeMatchOverMessage(std::uint32_t WinnerId)
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::MatchOver));
            Writer.WriteU32(WinnerId);
            return Writer.Take();
        }

        ByteBuffer MakeMatchRestartMessage()
        {
            NetWriter Writer;
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::MatchRestart)); //Solo el tipo: el propio mensaje ya es el aviso.
            return Writer.Take();
        }

        //[CAMBIO TANQUES] Cada cuántas correcciones de movimiento lo escribo en la consola, para no llenarla.
        constexpr int CorrectionLogInterval = 60;
#endif

#ifdef CLIENT
        //[CAMBIO TANQUES] La fuente del HUD está en Assets/ y la cargo con ruta relativa, como pide el enunciado para los recursos. Pruebo dos rutas:
        //"Assets/..." al ejecutar desde Visual Studio (que arranca en la carpeta del proyecto) y "../../Assets/..." al ejecutar el .exe desde x64/<Configuración>/.
        constexpr std::array<const char*, 2> HudFontPaths = {
            "Assets/LiberationSansNarrow-Bold.ttf",
            "../../Assets/LiberationSansNarrow-Bold.ttf"
        };
#endif
    }

    GameMode::GameMode(Scene& InScene, NetDriver& InNetDriver)
        : GameScene(InScene)
        , Driver(InNetDriver)
    {
        //[CAMBIO TANQUES] La Arena se crea igual en el servidor y en los clientes y no se replica porque nunca cambia. La escena es su dueña y yo me quedo un puntero.
        GameArena = GameScene.GetRoot().AddChild(std::make_unique<Arena>());

#ifdef SERVER
        //[CAMBIO TANQUES] Extra: el NetDriver me pregunta por cada ServerMove antes de aplicarlo. Le paso una lambda que llama a ValidateMove.
        //La lambda captura "this". No hay problema porque el Kernel destruye el GameMode antes que el NetDriver y después del bucle ya no llegan mensajes (igual que con el EventHandler del Kernel).
        Driver.SetMoveValidator([this](std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted)
            {
                return ValidateMove(PlayerId, Requested, OutAccepted);
            });
#endif
#ifdef CLIENT
        CreateHud(); //[CAMBIO TANQUES] El HUD solo existe en el cliente, el servidor no tiene ventana.
#endif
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
            //[CAMBIO TANQUES] Antes el servidor ignoraba los mensajes. Ahora atiende lo que piden los clientes (por ahora, disparar) y lo valida antes de hacer nada.
            //Las llaves del case hacen falta porque declaro variables dentro.
            NetReader Reader(Event.Payload);
            std::uint8_t MessageType = 0;
            if (!Reader.ReadU8(MessageType))
            {
                break; //Si no se puede leer ni el tipo, el mensaje está roto y lo tiro.
            }

            //Fire solo vale por TCP (bReliable). Si llega por otro canal lo descarto.
            if (MessageType == static_cast<std::uint8_t>(NetMessageType::Fire) && Event.bReliable)
            {
                OnFireRequest(Event.ConnectionId, Reader);
            }
            break;
        }
        //[CAMBIO TANQUES] Como ahora sí atiendo MessageReceived, este default solo recoge los eventos que el servidor no usa.
        default:
            break; // El servidor no recibe mas mensajes fiables de momento.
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

            //[CAMBIO TANQUES] Con 10 tipos de mensaje la cadena de if/else del proyecto base se hacía muy larga, así que la cambié por un switch (hago static_cast del byte al enum para usar sus nombres).
            switch (static_cast<NetMessageType>(MessageType))
            {
            case NetMessageType::Welcome:
                OnWelcome(Reader);
                break;
            case NetMessageType::SpawnActor:
                OnSpawnActor(Reader);
                break;
            case NetMessageType::DestroyActor:
                OnDestroyActor(Reader);
                break;
            case NetMessageType::SpawnProjectile:
                OnSpawnProjectile(Reader);
                break;
            case NetMessageType::HealthChanged:
                OnHealthChanged(Reader);
                break;
            case NetMessageType::ScoreChanged:
                OnScoreChanged(Reader);
                break;
            case NetMessageType::KingChanged:
                OnKingChanged(Reader);
                break;
            case NetMessageType::PlayerRespawn:
                OnPlayerRespawn(Reader);
                break;
            case NetMessageType::MatchOver:
                OnMatchOver(Reader);
                break;
            case NetMessageType::MatchRestart:
                OnMatchRestart();
                break;
            default:
                break; //Si llega un tipo que no conozco lo ignoro; nunca me fío de lo que llega por la red.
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
    //[CAMBIO TANQUES] El GameMode del proyecto base no tenía Tick. Se lo añadí para las reglas que van con el tiempo, y todos los temporizadores usan DeltaTime.
    void GameMode::Tick(float DeltaTime)
    {
        MatchClock += DeltaTime;

        //Extra: revancha automática unos segundos después del final.
        if (bMatchOver)
        {
            RestartTimer -= DeltaTime;
            if (RestartTimer <= 0.0f)
            {
                RestartMatch();
            }
        }

        UpdatePlayerTimers(DeltaTime);
        UpdateProjectiles();
    }

    void GameMode::OnClientConnected(std::uint32_t ConnectionId)
    {
        // El id de la conexion es tambien el NetId del personaje y el PlayerId del jugador.
        //[CAMBIO TANQUES] Le creo también su PlayerState (puntos, cadencia, reaparición...), que solo existe en el servidor.
        Players[ConnectionId] = PlayerState{};
        Players[ConnectionId].LastMoveTime = MatchClock;

        // Cada jugador aparece en un sitio distinto para no solaparse (hasta 4 huecos, luego se repite).
        //[CAMBIO TANQUES] Ahora el sitio lo elige ChooseSpawnPoint: la esquina más alejada de los demás tanques.
        const Vector2 SpawnPosition = ChooseSpawnPoint(ConnectionId);

        // En el servidor TODOS los actores son Authority: lo que el servidor dice, es lo cierto.
        SpawnTank(ConnectionId, SpawnPosition, NetRole::Authority);

        // 1) Le decimos al nuevo jugador quien es.
        Driver.SendReliable(ConnectionId, MakeWelcomeMessage(ConnectionId));

        // 2) Le contamos los personajes que YA existian (incluido el suyo, que acabamos de crear).
        //[CAMBIO TANQUES] Ahora no solo los personajes: con SendFullStateTo le mando también la vida, los puntos, el rey, las balas que hay en el aire y si la partida ya acabó (entrada tardía, R2).
        SendFullStateTo(ConnectionId);

        // 3) Avisamos a los DEMAS jugadores de que ha llegado uno nuevo (al nuevo ya se lo hemos contado en el paso 2).
        //[CAMBIO TANQUES] A los demás no les mando su vida ni sus puntos porque entra con vida llena y 0 puntos, que es lo que ya suponen.
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            if (Entry.first != ConnectionId)
            {
                Driver.SendReliable(Entry.first, MakeSpawnMessage(ConnectionId, SpawnPosition));
            }
        }

        std::printf("[Server] Jugador %u entra en la partida (%zu en total)\n", static_cast<unsigned>(ConnectionId), Tanks.size());
    }

    //[CAMBIO TANQUES] Entrada tardía: todo lo que necesita un cliente nuevo para ver la misma partida que los demás. Va todo por TCP, que además respeta este orden.
    void GameMode::SendFullStateTo(std::uint32_t ConnectionId) const
    {
        //Los tanques, con su vida y sus puntos.
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            Driver.SendReliable(ConnectionId, MakeSpawnMessage(Entry.first, Entry.second->GetTransform().GetPosition()));
            Driver.SendReliable(ConnectionId, MakeHealthChangedMessage(Entry.first, Entry.second->GetHealth().GetHealth()));

            //Uso find y no Players[...] porque la función es const, y [] podría crear una entrada nueva en el mapa.
            const std::unordered_map<std::uint32_t, PlayerState>::const_iterator State = Players.find(Entry.first);
            if (State != Players.end())
            {
                Driver.SendReliable(ConnectionId, MakeScoreChangedMessage(Entry.first, State->second.Score));
            }
        }

        //Quién es el rey. Va después de los tanques porque el cliente necesita el tanque para ponerle la corona.
        Driver.SendReliable(ConnectionId, MakeKingChangedMessage(KingId));

        //Las balas que están volando ahora.
        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            Driver.SendReliable(ConnectionId, MakeSpawnProjectileMessage(Entry.first, Entry.second->GetOwnerId(), Entry.second->GetTransform().GetPosition()));
        }

        //Y si la partida ya ha acabado, también se lo digo.
        if (bMatchOver)
        {
            Driver.SendReliable(ConnectionId, MakeMatchOverMessage(WinnerId));
        }
    }

    void GameMode::OnClientDisconnected(std::uint32_t ConnectionId)
    {
        //[CAMBIO TANQUES] Sus balas desaparecen con él, así ninguna da puntos a alguien que ya no está.
        //Primero apunto los ids y luego borro, porque borrar de un mapa mientras lo recorres rompe el iterador.
        std::vector<std::uint32_t> OwnedProjectiles;
        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            if (Entry.second->GetOwnerId() == ConnectionId)
            {
                OwnedProjectiles.push_back(Entry.first);
            }
        }
        for (const std::uint32_t ProjectileId : OwnedProjectiles)
        {
            RemoveProjectileEverywhere(ProjectileId);
        }

        DestroyTank(ConnectionId);
        Players.erase(ConnectionId);
        Driver.SendReliable(AllConnections, MakeDestroyMessage(ConnectionId));

        //[CAMBIO TANQUES] Si se va el rey, la corona pasa al que más puntos tenga.
        if (ConnectionId == KingId)
        {
            ChooseKingByScore();
        }

        std::printf("[Server] Jugador %u sale de la partida (%zu restantes)\n", static_cast<unsigned>(ConnectionId), Tanks.size());
    }

    //[CAMBIO TANQUES] Un cliente pide disparar. El servidor no se fía de nada, así que lo comprueba todo antes de crear la bala (R5).
    void GameMode::OnFireRequest(std::uint32_t ConnectionId, NetReader& Reader)
    {
        float DirX = 0.0f;
        float DirY = 0.0f;
        if (!Reader.ReadFloat(DirX) || !Reader.ReadFloat(DirY))
        {
            return; //Mensaje cortado: NetReader devuelve false y lo descarto.
        }

        //Si la partida ha acabado no se dispara.
        if (bMatchOver)
        {
            return;
        }

        //El que dispara es el dueño de la conexión, nunca un id que venga en el mensaje. Así nadie dispara haciéndose pasar por otro.
        Tank* Shooter = FindTank(ConnectionId);
        const std::unordered_map<std::uint32_t, PlayerState>::iterator State = Players.find(ConnectionId);
        if (Shooter == nullptr || State == Players.end() || Shooter->IsDead())
        {
            return;
        }

        if (State->second.FireCooldown > 0.0f || CountProjectilesOf(ConnectionId) >= GameRules::MaxProjectilesPerPlayer)
        {
            return; //Dispara demasiado rápido o ya tiene todas sus balas en el aire.
        }

        const Vector2 Direction{ DirX, DirY };
        const float LengthSquared = Direction.LengthSquared();
        if (!std::isfinite(DirX) || !std::isfinite(DirY) || LengthSquared < MinAimLengthSquared || LengthSquared > MaxAimLengthSquared)
        {
            return; //Dirección rara (NaN o que no es unitaria): así un cliente trucado no puede sacar balas más rápidas.
        }

        //Todo bien: el servidor crea la bala delante del cañón y avisa a todos.
        const Vector2 UnitDirection = Direction.Normalized();
        const Vector2 MuzzlePosition = Shooter->GetTransform().GetPosition()
            + UnitDirection * (GameRules::TankRadius + GameRules::ProjectileRadius + MuzzleGap);

        const std::uint32_t ProjectileId = NextProjectileId++; //Uso el id y lo incremento para la siguiente bala.
        Projectile* NewProjectile = SpawnProjectileActor(ProjectileId, ConnectionId, MuzzlePosition, NetRole::Authority);
        NewProjectile->EnableServerMovement(*GameArena, UnitDirection * GameRules::ProjectileSpeed); //La velocidad la pone el servidor, no el cliente.

        State->second.FireCooldown = GameRules::ServerFireCooldown;
        Driver.SendReliable(AllConnections, MakeSpawnProjectileMessage(ProjectileId, ConnectionId, MuzzlePosition));
    }

    //[CAMBIO TANQUES] Extra de validación de velocidad y colisiones en el servidor: el NetDriver me pregunta por cada ServerMove. Devuelvo false para tirarlo o true con la posición que acepto (a lo mejor corregida).
    bool GameMode::ValidateMove(std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted)
    {
        Tank* PlayerTank = FindTank(PlayerId);
        const std::unordered_map<std::uint32_t, PlayerState>::iterator State = Players.find(PlayerId);
        if (PlayerTank == nullptr || State == Players.end())
        {
            return false;
        }

        PlayerState& Info = State->second; //Referencia para cambiar el PlayerState que hay dentro del mapa sin copiarlo.

        //Un tanque caído no se mueve aunque un cliente trucado lo intente.
        if (PlayerTank->IsDead())
        {
            return false;
        }

        //Al reaparecer pueden llegar ServerMove viejos, enviados antes de que el cliente recibiera PlayerRespawn. Los ignoro hasta que llega uno cerca del punto de aparición.
        //Probándolo vi que con un margen grande se colaba algún ServerMove viejo y el servidor frenaba a un jugador que no hacía trampas, por eso RespawnSyncRadius es solo de 20 px.
        if (Info.bAwaitingRespawnSync)
        {
            if (DistanceSquared(Requested, Info.RespawnPosition) > GameRules::RespawnSyncRadius * GameRules::RespawnSyncRadius)
            {
                return false;
            }
            Info.bAwaitingRespawnSync = false;
        }

        //Velocidad máxima: en "Elapsed" segundos no se puede recorrer más de MaxDistance (con los márgenes de GameRules).
        const float Elapsed = MatchClock - Info.LastMoveTime;
        Info.LastMoveTime = MatchClock;
        const float MaxDistance = GameRules::TankSpeed * (Elapsed + GameRules::MoveTimeMargin) * GameRules::MoveSpeedTolerance;

        const Vector2 Current = PlayerTank->GetTransform().GetPosition();
        const Vector2 Delta = Requested - Current;
        Vector2 Target = Requested;

        if (Delta.LengthSquared() > MaxDistance * MaxDistance)
        {
            //Si va demasiado rápido no lo rechazo del todo, solo le dejo avanzar lo permitido. Así alguien con un pico de lag no se queda congelado.
            Target = Current + Delta.Normalized() * MaxDistance;
            ++Info.MoveCorrections;
            if (Info.MoveCorrections % CorrectionLogInterval == 1)
            {
                std::printf("[Server] Movimiento del jugador %u corregido: va mas rapido de lo permitido\n", static_cast<unsigned>(PlayerId));
            }
        }

        //Y nunca dentro de una pared: el servidor también mira las colisiones con la misma Arena que el cliente.
        OutAccepted = GameArena->ResolveCircle(Target, GameRules::TankRadius);
        return true;
    }

    //[CAMBIO TANQUES] Temporizadores de cada jugador: la cadencia de disparo y la cuenta atrás para reaparecer.
    void GameMode::UpdatePlayerTimers(float DeltaTime)
    {
        //Con la partida acabada ya no corre nada hasta la revancha.
        if (bMatchOver)
        {
            return;
        }

        //Con "&" (sin const) porque voy a cambiar el PlayerState de dentro del mapa.
        for (std::pair<const std::uint32_t, PlayerState>& Entry : Players)
        {
            PlayerState& State = Entry.second;

            if (State.FireCooldown > 0.0f)
            {
                State.FireCooldown -= DeltaTime;
            }

            const Tank* PlayerTank = FindTank(Entry.first);
            if (PlayerTank != nullptr && PlayerTank->IsDead())
            {
                State.RespawnTimer -= DeltaTime;
                if (State.RespawnTimer <= 0.0f)
                {
                    RespawnPlayer(Entry.first); //RespawnPlayer no añade ni borra jugadores de Players, así que puedo llamarlo dentro del bucle.
                }
            }
        }
    }

    //[CAMBIO TANQUES] Impactos de las balas. Se calculan en el servidor, como dice el enunciado para los choques que afectan a la partida.
    void GameMode::UpdateProjectiles()
    {
        //Igual que en OnClientDisconnected: primero apunto qué balas sobran y luego las borro.
        std::vector<std::uint32_t> ToRemove;

        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            const Projectile& Bullet = *Entry.second;

            //Ha rebotado demasiado o lleva mucho tiempo volando (lo marca su ProjectileMovementComponent).
            if (Bullet.IsExpired())
            {
                ToRemove.push_back(Entry.first);
                continue;
            }

            if (bMatchOver)
            {
                continue; //Con la partida acabada las balas ya no hacen daño.
            }

            for (const std::pair<const std::uint32_t, Tank*>& TankEntry : Tanks)
            {
                const Tank& Target = *TankEntry.second;
                if (Target.IsDead())
                {
                    continue;
                }

                //Tu propia bala no te da al salir del cañón, pero sí después de rebotar. Forma parte del giro: si calculas mal el rebote te la comes tú.
                const bool bOwnBullet = (TankEntry.first == Bullet.GetOwnerId());
                if (bOwnBullet && Bullet.GetBounceCount() == 0)
                {
                    continue;
                }

                if (Bullet.GetCollider().Overlaps(Target.GetCollider()))
                {
                    ApplyHit(Bullet.GetOwnerId(), TankEntry.first);
                    ToRemove.push_back(Entry.first);
                    break; //Una bala solo le puede dar a un tanque.
                }
            }
        }

        for (const std::uint32_t ProjectileId : ToRemove)
        {
            RemoveProjectileEverywhere(ProjectileId);
        }
    }

    //[CAMBIO TANQUES] Qué pasa cuando una bala da a un tanque: vida, puntos, rey y victoria. Lo decide todo el servidor y lo manda por TCP.
    void GameMode::ApplyHit(std::uint32_t ShooterId, std::uint32_t VictimId)
    {
        Tank* Victim = FindTank(VictimId);
        if (Victim == nullptr)
        {
            return;
        }

        //1) Vida.
        HealthComponent& VictimHealth = Victim->GetHealth();
        const bool bJustDied = VictimHealth.ApplyDamage(GameRules::ProjectileDamage);
        Driver.SendReliable(AllConnections, MakeHealthChangedMessage(VictimId, VictimHealth.GetHealth()));

        if (bJustDied)
        {
            const std::unordered_map<std::uint32_t, PlayerState>::iterator VictimState = Players.find(VictimId);
            if (VictimState != Players.end())
            {
                VictimState->second.RespawnTimer = GameRules::RespawnDelay; //Empieza la cuenta atrás para reaparecer.
            }
            std::printf("[Server] El jugador %u ha caido (reaparece en %.0f s)\n", static_cast<unsigned>(VictimId), static_cast<double>(GameRules::RespawnDelay));
        }

        //2) Puntos. Si te das con tu propio rebote pierdes vida pero nadie gana puntos.
        if (ShooterId == VictimId)
        {
            std::printf("[Server] El jugador %u se ha dado con su propio rebote\n", static_cast<unsigned>(VictimId));
            return;
        }

        if (Players.find(ShooterId) == Players.end())
        {
            return; //El que disparó ya se ha desconectado.
        }

        //3) El giro del Rey de la Arena: darle al rey vale doble y le quitas la corona.
        const bool bVictimWasKing = (VictimId == KingId);
        AddScore(ShooterId, bVictimWasKing ? GameRules::KingHitPoints : GameRules::HitPoints);

        if (bVictimWasKing || KingId == GameRules::NoKing)
        {
            SetKing(ShooterId); //El primero en puntuar se lleva la corona, y luego se la lleva quien le dé al rey.
        }

        //4) Victoria (R8).
        if (Players[ShooterId].Score >= GameRules::TargetScore)
        {
            EndMatch(ShooterId);
        }
    }

    //[CAMBIO TANQUES] Suma los puntos y se lo dice a todos con ScoreChanged.
    void GameMode::AddScore(std::uint32_t PlayerId, std::uint16_t Points)
    {
        PlayerState& State = Players[PlayerId];
        State.Score = static_cast<std::uint16_t>(State.Score + Points); //El static_cast hace falta porque al sumar dos uint16_t C++ los pasa a int.
        Driver.SendReliable(AllConnections, MakeScoreChangedMessage(PlayerId, State.Score));
        std::printf("[Server] Jugador %u: %u puntos\n", static_cast<unsigned>(PlayerId), static_cast<unsigned>(State.Score));
    }

    //[CAMBIO TANQUES] Cambia el rey y avisa con KingChanged (solo si cambia de verdad, para no repetir mensajes).
    void GameMode::SetKing(std::uint32_t NewKingId)
    {
        if (NewKingId == KingId)
        {
            return;
        }

        KingId = NewKingId;
        Driver.SendReliable(AllConnections, MakeKingChangedMessage(KingId));
        std::printf("[Server] Nuevo rey de la arena: jugador %u\n", static_cast<unsigned>(KingId));
    }

    //[CAMBIO TANQUES] Cuando se va el rey, la corona pasa al que más puntos tenga.
    void GameMode::ChooseKingByScore()
    {
        std::uint32_t BestPlayer = GameRules::NoKing;
        std::uint16_t BestScore = 0;

        for (const std::pair<const std::uint32_t, PlayerState>& Entry : Players)
        {
            //">" estricto y, si empatan, el id más bajo, para que el resultado no dependa del orden del unordered_map.
            const bool bBetter = Entry.second.Score > BestScore
                || (Entry.second.Score == BestScore && BestScore > 0 && Entry.first < BestPlayer);
            if (bBetter)
            {
                BestPlayer = Entry.first;
                BestScore = Entry.second.Score;
            }
        }

        //Si nadie tiene puntos no hay rey. No uso SetKing porque KingId puede ser todavía el del que se ha ido y tengo que avisar igual.
        if (BestPlayer == GameRules::NoKing)
        {
            KingId = GameRules::NoKing;
            Driver.SendReliable(AllConnections, MakeKingChangedMessage(KingId));
            return;
        }

        SetKing(BestPlayer);
    }

    //[CAMBIO TANQUES] Reaparición: vida llena y a la esquina más alejada.
    void GameMode::RespawnPlayer(std::uint32_t PlayerId)
    {
        Tank* PlayerTank = FindTank(PlayerId);
        if (PlayerTank == nullptr)
        {
            return;
        }

        const Vector2 SpawnPosition = ChooseSpawnPoint(PlayerId);
        PlayerTank->GetHealth().ResetHealth();
        PlayerTank->TeleportTo(SpawnPosition, GameArena->GetCenter());

        //Hasta que su cliente se entere, ignoro sus ServerMove viejos (ver ValidateMove).
        const std::unordered_map<std::uint32_t, PlayerState>::iterator State = Players.find(PlayerId);
        if (State != Players.end())
        {
            State->second.RespawnTimer = 0.0f;
            State->second.bAwaitingRespawnSync = true;
            State->second.RespawnPosition = SpawnPosition;
            State->second.LastMoveTime = MatchClock;
        }

        //Hay que avisar al dueño: su cliente ignora el WorldState para su propio tanque y, si no se lo dijera, su siguiente ServerMove desharía el cambio (lo avisa el enunciado en el apartado 4.1).
        Driver.SendReliable(AllConnections, MakePlayerRespawnMessage(PlayerId, SpawnPosition));
        std::printf("[Server] El jugador %u reaparece\n", static_cast<unsigned>(PlayerId));
    }

    //[CAMBIO TANQUES] Fin de partida: el servidor decide el ganador y todos se enteran con MatchOver (R8).
    void GameMode::EndMatch(std::uint32_t InWinnerId)
    {
        bMatchOver = true;
        WinnerId = InWinnerId;
        RestartTimer = GameRules::RestartDelay;
        Driver.SendReliable(AllConnections, MakeMatchOverMessage(WinnerId));
        std::printf("[Server] *** FIN DE LA PARTIDA: gana el jugador %u (revancha en %.0f s) ***\n",
            static_cast<unsigned>(WinnerId), static_cast<double>(GameRules::RestartDelay));
    }

    //[CAMBIO TANQUES] Extra de reinicio de partida: la revancha empieza sola unos segundos después del final.
    void GameMode::RestartMatch()
    {
        //1) Primero el aviso, para que los clientes salgan del fin de partida antes de recibir lo demás. Por TCP los mensajes llegan en este mismo orden.
        bMatchOver = false;
        WinnerId = 0;
        Driver.SendReliable(AllConnections, MakeMatchRestartMessage());

        //2) Quito las balas que quedaran en el aire.
        std::vector<std::uint32_t> AllProjectiles;
        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            AllProjectiles.push_back(Entry.first);
        }
        for (const std::uint32_t ProjectileId : AllProjectiles)
        {
            RemoveProjectileEverywhere(ProjectileId);
        }

        //3) Nadie es rey y todos vuelven a 0.
        KingId = GameRules::NoKing;
        Driver.SendReliable(AllConnections, MakeKingChangedMessage(KingId));

        for (std::pair<const std::uint32_t, PlayerState>& Entry : Players)
        {
            Entry.second.Score = 0;
            Entry.second.FireCooldown = 0.0f;
            Driver.SendReliable(AllConnections, MakeScoreChangedMessage(Entry.first, Entry.second.Score));
        }

        //4) Todos reaparecen con la vida llena (RespawnPlayer no añade ni borra tanques de Tanks).
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            RespawnPlayer(Entry.first);
        }

        std::printf("[Server] *** REVANCHA: empieza una nueva partida ***\n");
    }

    //[CAMBIO TANQUES] Destruye la bala en el servidor y avisa a todos con DestroyActor.
    void GameMode::RemoveProjectileEverywhere(std::uint32_t NetId)
    {
        DestroyProjectile(NetId);
        Driver.SendReliable(AllConnections, MakeDestroyMessage(NetId));
    }

    //[CAMBIO TANQUES] Elijo la esquina más lejos de los demás tanques vivos para no aparecer delante de nadie. Si no hay nadie, una esquina según el id.
    Vector2 GameMode::ChooseSpawnPoint(std::uint32_t PlayerId) const
    {
        const std::array<Vector2, 4>& SpawnPoints = GameArena->GetSpawnPoints();
        std::size_t BestIndex = (PlayerId - 1) % SpawnPoints.size();
        float BestDistance = -1.0f; //Empiezo en -1 para que cualquier distancia real sea mayor.

        for (std::size_t Index = 0; Index < SpawnPoints.size(); ++Index)
        {
            //Para cada esquina miro el enemigo más cercano y me quedo con la esquina donde ese enemigo está más lejos.
            float ClosestEnemy = std::numeric_limits<float>::max();
            bool bAnyEnemy = false;

            for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
            {
                if (Entry.first == PlayerId || Entry.second->IsDead())
                {
                    continue;
                }

                bAnyEnemy = true;
                const float DistanceSq = DistanceSquared(SpawnPoints[Index], Entry.second->GetTransform().GetPosition());
                if (DistanceSq < ClosestEnemy)
                {
                    ClosestEnemy = DistanceSq;
                }
            }

            if (bAnyEnemy && ClosestEnemy > BestDistance)
            {
                BestDistance = ClosestEnemy;
                BestIndex = Index;
            }
        }

        return SpawnPoints[BestIndex];
    }

    //[CAMBIO TANQUES] Cuántas balas tiene un jugador en el aire, para el límite de MaxProjectilesPerPlayer.
    int GameMode::CountProjectilesOf(std::uint32_t OwnerId) const
    {
        int Count = 0;
        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            if (Entry.second->GetOwnerId() == OwnerId)
            {
                ++Count;
            }
        }
        return Count;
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
        std::printf("[Client] Welcome: soy el jugador %u. WASD/flechas: mover | Espacio: disparar\n", static_cast<unsigned>(PlayerId));
        RefreshHud(); //[CAMBIO TANQUES] Ya sé quién soy, así que el HUD puede poner "Eres el jugador N".
    }

    void GameMode::OnSpawnActor(NetReader& Reader)
    {
        std::uint32_t NetId = 0;
        Vector2 Position;
        if (!Reader.ReadU32(NetId) || !Reader.ReadFloat(Position.X) || !Reader.ReadFloat(Position.Y))
        {
            return;
        }

        // Idempotente: si ya existe, se ignora. Defensa tipica en red: un mensaje que puede
        // repetirse no debe crear dos copias del mismo actor.
        if (FindTank(NetId) != nullptr)
        {
            return;
        }

        if (NetId == Driver.GetLocalPlayerId())
        {
            // Mi personaje. AutonomousProxy: lo muevo YO (PlayerController) y el servidor se limita a seguirme.
            //[CAMBIO TANQUES] Ahora es un Tank y al PlayerController le paso también la Arena y el NetDriver. Me guardo su puntero para quitar el disparo al acabar la partida.
            Tank* LocalTank = SpawnTank(NetId, Position, NetRole::AutonomousProxy);
            LocalController = GameScene.GetRoot().AddChild(
                std::make_unique<PlayerController>(*LocalTank, *GameArena, Driver, GameRules::TankSpeed));
        }
        else
        {
            // Personaje de otro jugador. SimulatedProxy: solo reproduce lo que el servidor dice.
            SpawnTank(NetId, Position, NetRole::SimulatedProxy);
        }

        //[CAMBIO TANQUES] Lo apunto en el marcador con 0. try_emplace solo lo mete si no estaba, porque los puntos de verdad llegan con ScoreChanged.
        Scores.try_emplace(NetId, static_cast<std::uint16_t>(0));
        std::printf("[Client] Aparece el tanque del jugador %u\n", static_cast<unsigned>(NetId));
        RefreshHud();
    }

    void GameMode::OnDestroyActor(NetReader& Reader)
    {
        std::uint32_t NetId = 0;
        if (!Reader.ReadU32(NetId))
        {
            return;
        }

        //[CAMBIO TANQUES] Ahora DestroyActor vale para tanques y balas (no se mezclan porque las balas empiezan en 1000).
        if (Projectiles.find(NetId) != Projectiles.end())
        {
            DestroyProjectile(NetId);
            return;
        }

        // Nunca destruimos NUESTRO personaje por orden de la red: el PlayerController guarda una
        // referencia a el y quedaria colgando.
        if (NetId == Driver.GetLocalPlayerId())
        {
            return;
        }

        //[CAMBIO TANQUES] Si era el rey, su corona (que es hija suya) se destruye con él, así que pongo el puntero a nullptr antes para no apuntar a memoria borrada.
        if (NetId == KingId)
        {
            CurrentCrown = nullptr;
        }

        DestroyTank(NetId);
        Scores.erase(NetId);
        std::printf("[Client] El jugador %u se ha ido\n", static_cast<unsigned>(NetId));
        RefreshHud();
    }

    //[CAMBIO TANQUES] El servidor ha creado una bala: creo mi copia (SimulatedProxy).
    void GameMode::OnSpawnProjectile(NetReader& Reader)
    {
        std::uint32_t NetId = 0;
        std::uint32_t OwnerId = 0;
        Vector2 Position;
        if (!Reader.ReadU32(NetId) || !Reader.ReadU32(OwnerId) || !Reader.ReadFloat(Position.X) || !Reader.ReadFloat(Position.Y))
        {
            return;
        }

        if (Projectiles.find(NetId) != Projectiles.end())
        {
            return; //Si ya existe la ignoro, igual que en OnSpawnActor.
        }

        //El cliente no mueve la bala (no llama a EnableServerMovement), solo la dibuja donde diga el servidor.
        SpawnProjectileActor(NetId, OwnerId, Position, NetRole::SimulatedProxy);
    }

    //[CAMBIO TANQUES] El servidor me dice la vida de un tanque: copio el valor y actualizo lo que se ve. El cliente nunca la calcula.
    void GameMode::OnHealthChanged(NetReader& Reader)
    {
        std::uint32_t PlayerId = 0;
        std::uint8_t Health = 0;
        if (!Reader.ReadU32(PlayerId) || !Reader.ReadU8(Health))
        {
            return;
        }

        Tank* PlayerTank = FindTank(PlayerId);
        if (PlayerTank == nullptr)
        {
            return;
        }

        PlayerTank->GetHealth().SetHealth(Health);
        PlayerTank->RefreshHealthVisuals();
        if (bMatchOver && PlayerId != WinnerId)
        {
            PlayerTank->ShowAsDefeated(); //Si la partida ya acabó, los que perdieron siguen grises aunque les llegue un cambio de vida.
        }

        if (PlayerTank->IsDead())
        {
            std::printf("[Client] El jugador %u ha caido!\n", static_cast<unsigned>(PlayerId));

            if (GameHud != nullptr && PlayerId == Driver.GetLocalPlayerId() && !bMatchOver)
            {
                GameHud->SetCenterMessage("TE HAN DADO\nReapareces en " + std::to_string(static_cast<int>(GameRules::RespawnDelay)) + " s");
            }
        }
    }

    //[CAMBIO TANQUES] Puntos nuevos de un jugador: los guardo y los enseño en la consola y en el HUD.
    void GameMode::OnScoreChanged(NetReader& Reader)
    {
        std::uint32_t PlayerId = 0;
        std::uint16_t Score = 0;
        if (!Reader.ReadU32(PlayerId) || !Reader.ReadU16(Score))
        {
            return;
        }

        Scores[PlayerId] = Score;
        PrintScoreboard();
        RefreshHud();
    }

    //[CAMBIO TANQUES] Hay un rey nuevo (o ninguno): muevo la corona.
    void GameMode::OnKingChanged(NetReader& Reader)
    {
        std::uint32_t NewKingId = 0;
        if (!Reader.ReadU32(NewKingId))
        {
            return;
        }

        MoveCrownTo(NewKingId);

        if (NewKingId != GameRules::NoKing)
        {
            std::printf("[Client] El jugador %u es el nuevo REY DE LA ARENA (darle vale doble)\n", static_cast<unsigned>(NewKingId));
        }
        RefreshHud();
    }

    //[CAMBIO TANQUES] El servidor ha hecho reaparecer a un jugador.
    void GameMode::OnPlayerRespawn(NetReader& Reader)
    {
        std::uint32_t PlayerId = 0;
        Vector2 Position;
        if (!Reader.ReadU32(PlayerId) || !Reader.ReadFloat(Position.X) || !Reader.ReadFloat(Position.Y))
        {
            return;
        }

        Tank* PlayerTank = FindTank(PlayerId);
        if (PlayerTank == nullptr)
        {
            return;
        }

        //Teletransporte (ver Tank::TeleportTo). En mi tanque esto es lo que vale: el servidor me ha movido y mi siguiente ServerMove ya sale desde aquí.
        PlayerTank->GetHealth().ResetHealth();
        PlayerTank->TeleportTo(Position, GameArena->GetCenter());
        PlayerTank->RefreshHealthVisuals();

        if (GameHud != nullptr && PlayerId == Driver.GetLocalPlayerId() && !bMatchOver)
        {
            GameHud->SetCenterMessage(""); //Quito el "te han dado".
        }
    }

    //[CAMBIO TANQUES] Fin de partida (R8): el resultado sale en pantalla y en consola, y los que pierden se quedan grises.
    void GameMode::OnMatchOver(NetReader& Reader)
    {
        std::uint32_t InWinnerId = 0;
        if (!Reader.ReadU32(InWinnerId))
        {
            return;
        }

        bMatchOver = true;
        WinnerId = InWinnerId;

        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            if (Entry.first != WinnerId)
            {
                Entry.second->ShowAsDefeated();
            }
        }

        if (LocalController != nullptr)
        {
            LocalController->SetFiringEnabled(false);
        }

        const bool bIWon = (WinnerId == Driver.GetLocalPlayerId());
        std::printf("\n[Client] ======== FIN DE LA PARTIDA ========\n");
        std::printf("[Client] Gana el jugador %u %s\n", static_cast<unsigned>(WinnerId), bIWon ? "(TU! Enhorabuena)" : "");
        PrintScoreboard();

        if (GameHud != nullptr)
        {
            const std::string Title = bIWon ? "HAS GANADO" : "Gana el jugador " + std::to_string(WinnerId);
            GameHud->SetCenterMessage(Title + "\nRevancha en " + std::to_string(static_cast<int>(GameRules::RestartDelay)) + " s");
        }
    }

    //[CAMBIO TANQUES] Empieza la revancha: lo dejo todo como al principio.
    void GameMode::OnMatchRestart()
    {
        bMatchOver = false;
        WinnerId = 0;

        //Todos vuelven a su color (los PlayerRespawn que llegan después les llenan la vida).
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            Entry.second->RefreshHealthVisuals();
        }

        if (LocalController != nullptr)
        {
            LocalController->SetFiringEnabled(true);
        }

        if (GameHud != nullptr)
        {
            GameHud->SetCenterMessage("");
        }

        std::printf("\n[Client] ======== REVANCHA: nueva partida ========\n");
        RefreshHud();
    }

    //[CAMBIO TANQUES] Cambia la corona de tanque. En realidad no la muevo: quito la vieja y creo otra, así no tengo que cambiar un hijo de padre.
    void GameMode::MoveCrownTo(std::uint32_t NewKingId)
    {
        //Quito la corona del rey anterior (RemoveChild la destruye).
        if (CurrentCrown != nullptr)
        {
            if (Actor* OldKing = CurrentCrown->GetParent())
            {
                OldKing->RemoveChild(CurrentCrown);
            }
            CurrentCrown = nullptr;
        }

        KingId = NewKingId;

        //Y creo otra colgando del tanque del nuevo rey, que al ser su hija le sigue a todas partes.
        if (Tank* NewKing = FindTank(NewKingId))
        {
            CurrentCrown = NewKing->AddChild(std::make_unique<Crown>(GameRules::TankRadius));
        }
    }

    //[CAMBIO TANQUES] El marcador también sale por consola (con printf, como el resto de mensajes del engine) por si no hay HUD.
    void GameMode::PrintScoreboard() const
    {
        std::printf("[Client] Marcador (meta %u):", static_cast<unsigned>(GameRules::TargetScore));
        for (const std::pair<const std::uint32_t, std::uint16_t>& Entry : Scores)
        {
            std::printf("  J%u=%u%s", static_cast<unsigned>(Entry.first), static_cast<unsigned>(Entry.second),
                Entry.first == KingId ? "(rey)" : "");
        }
        std::printf("\n");
    }

    //[CAMBIO TANQUES] Extra de texto en pantalla: carga la fuente y crea el HUD.
    void GameMode::CreateHud()
    {
        //std::make_shared porque la fuente la comparten todos los textos del HUD (ver TextRenderComponent).
        std::shared_ptr<sf::Font> HudFont = std::make_shared<sf::Font>();

        for (const char* Path : HudFontPaths)
        {
            if (HudFont->openFromFile(Path))
            {
                GameHud = GameScene.GetRoot().AddChild(std::make_unique<Hud>(std::move(HudFont)));
                RefreshHud();
                return;
            }
        }

        //Sin fuente el juego funciona igual y el marcador se ve en la consola.
        std::printf("[Client] No se encontro la fuente del HUD (Assets/): marcador solo por consola\n");
    }

    //[CAMBIO TANQUES] Vuelve a escribir el HUD con lo que hay ahora. Lo llamo cada vez que llega un mensaje que cambia algo de lo que se ve.
    void GameMode::RefreshHud()
    {
        if (GameHud == nullptr)
        {
            return;
        }

        const std::uint32_t LocalId = Driver.GetLocalPlayerId();

        //Queda algo así: "Meta 10   |   J1: 3 (rey)    J2: 1 (tu)".
        std::string ScoreLine = "Meta " + std::to_string(GameRules::TargetScore) + "   |  ";
        for (const std::pair<const std::uint32_t, std::uint16_t>& Entry : Scores)
        {
            ScoreLine += "  J" + std::to_string(Entry.first) + ": " + std::to_string(Entry.second);
            if (Entry.first == KingId)
            {
                ScoreLine += " (rey)";
            }
            if (Entry.first == LocalId)
            {
                ScoreLine += " (tu)";
            }
            ScoreLine += "  ";
        }
        GameHud->SetScoreLine(ScoreLine);

        //Hasta que llega el Welcome, LocalId vale 0 y todavía no sé quién soy.
        GameHud->SetInfoLine(LocalId == 0
            ? "Conectando con el servidor..."
            : "Eres el jugador " + std::to_string(LocalId) + "   |   WASD / flechas: mover   |   Espacio: disparar   |   Dar al rey vale doble");
    }
#endif

    // =========================================================================================
    //  COMUN
    // =========================================================================================

    //[CAMBIO TANQUES] Es el SpawnCharacter del proyecto base adaptado al Tank: crea el actor, lo cuelga de la escena, lo guarda en el mapa y lo registra para replicarse.
    Tank* GameMode::SpawnTank(std::uint32_t NetId, const Vector2& Position, NetRole Role)
    {
        std::unique_ptr<Tank> NewTank = std::make_unique<Tank>("Player" + std::to_string(NetId), GetPlayerColor(NetId));

        NewTank->SetNetId(NetId);
        NewTank->SetNetRole(Role);

        //Al aparecer el cañón mira al centro de la arena (igual en todas las máquinas). TeleportTo además pone la posición replicada, que es donde empieza la interpolación.
        NewTank->TeleportTo(Position, GameArena->GetCenter());

        Tank* RawPointer = GameScene.GetRoot().AddChild(std::move(NewTank));
        Tanks[NetId] = RawPointer;
        Driver.RegisterReplicatedActor(*RawPointer);
        return RawPointer;
    }

    //[CAMBIO TANQUES] Es el DestroyCharacter del proyecto base adaptado al Tank.
    void GameMode::DestroyTank(std::uint32_t NetId)
    {
        const std::unordered_map<std::uint32_t, Tank*>::iterator Found = Tanks.find(NetId);
        if (Found == Tanks.end())
        {
            return;
        }

        // Primero se DESREGISTRA y luego se destruye: el NetDriver no debe quedarse con un puntero colgante.
        Driver.UnregisterReplicatedActor(NetId);
        GameScene.GetRoot().RemoveChild(Found->second);
        Tanks.erase(Found);
    }

    //[CAMBIO TANQUES] Lo mismo para las balas. Solo las creo desde HandleNetEvent y GameMode::Tick, nunca en mitad del recorrido del árbol.
    Projectile* GameMode::SpawnProjectileActor(std::uint32_t NetId, std::uint32_t OwnerId, const Vector2& Position, NetRole Role)
    {
        std::unique_ptr<Projectile> NewProjectile = std::make_unique<Projectile>(OwnerId, GetPlayerColor(OwnerId));

        NewProjectile->SetNetId(NetId);
        NewProjectile->SetNetRole(Role);
        NewProjectile->GetTransform().SetPosition(Position);
        NewProjectile->SetReplicatedPosition(Position); // Punto de partida de la interpolacion.

        Projectile* RawPointer = GameScene.GetRoot().AddChild(std::move(NewProjectile));
        Projectiles[NetId] = RawPointer;

        //Al registrarla, su posición va en el WorldState (UDP) como la de los tanques, sin escribir ningún mensaje nuevo.
        Driver.RegisterReplicatedActor(*RawPointer);
        return RawPointer;
    }

    //[CAMBIO TANQUES] Igual que DestroyTank: primero se desregistra y luego se destruye.
    void GameMode::DestroyProjectile(std::uint32_t NetId)
    {
        const std::unordered_map<std::uint32_t, Projectile*>::iterator Found = Projectiles.find(NetId);
        if (Found == Projectiles.end())
        {
            return;
        }

        Driver.UnregisterReplicatedActor(NetId);
        GameScene.GetRoot().RemoveChild(Found->second);
        Projectiles.erase(Found);
    }

    //[CAMBIO TANQUES] Busca un tanque por su NetId. Uso find y no Tanks[NetId] porque la función es const y [] crearía una entrada vacía.
    Tank* GameMode::FindTank(std::uint32_t NetId) const
    {
        const std::unordered_map<std::uint32_t, Tank*>::const_iterator Found = Tanks.find(NetId);
        return (Found != Tanks.end()) ? Found->second : nullptr;
    }
}
