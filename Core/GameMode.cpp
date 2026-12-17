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
#include <cmath>   // std::isfinite
#include <cstdio>
#include <limits>  // std::numeric_limits
#include <memory>
#include <string>
#include <vector>

namespace Engine
{
    // Todo lo del namespace anonimo es PRIVADO de este .cpp (nadie mas puede usarlo).
    namespace
    {
        // Un color por jugador, segun su id. Como depende solo del id, todos los clientes ven
        // el mismo color para el mismo jugador (y sus balas son de su color).
        const std::array<sf::Color, 5> PlayerColors = {
            sf::Color::Green, sf::Color(80, 140, 255), sf::Color::Yellow, sf::Color::Cyan, sf::Color::Magenta
        };

        const sf::Color& GetPlayerColor(std::uint32_t PlayerId)
        {
            return PlayerColors[(PlayerId - 1) % PlayerColors.size()];
        }

#ifdef SERVER
        // Una direccion de disparo valida tiene que ser (casi) unitaria. Lo comprobamos al
        // cuadrado: 0.9^2 = 0.81 y 1.1^2 = 1.21.
        constexpr float MinAimLengthSquared = 0.81f;
        constexpr float MaxAimLengthSquared = 1.21f;

        // Hueco entre el borde del tanque y la bala al salir del canon.
        constexpr float MuzzleGap = 2.0f;

        // ---- Funciones que construyen los mensajes del protocolo (ver NetProtocol.h) ----
        // Siempre igual: tipo (u8) + campos en el orden documentado. Mensajes pequenos,
        // serializados campo a campo.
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
            Writer.WriteU8(Health); // La vida maxima es 3: cabe de sobra en 1 byte.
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
            Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::MatchRestart));
            return Writer.Take();
        }

        // Cada cuantas correcciones de movimiento se avisa por consola (para no llenarla).
        constexpr int CorrectionLogInterval = 60;
#endif

#ifdef CLIENT
        // La fuente del HUD va en Assets/ y se carga con ruta RELATIVA. Se prueban dos sitios:
        //   - "Assets/..."       -> ejecutando desde Visual Studio (directorio de trabajo = carpeta del proyecto)
        //   - "../../Assets/..." -> ejecutando el .exe directamente desde x64/<Configuracion>/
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
        // La Arena se crea IGUAL en el servidor y en los clientes (no se replica: nunca cambia).
        // La escena pasa a ser su duena; nosotros nos quedamos un puntero no propietario.
        GameArena = GameScene.GetRoot().AddChild(std::make_unique<Arena>());

#ifdef SERVER
        // Extra: el NetDriver nos consultara cada ServerMove antes de aplicarlo. La lambda
        // captura "this": es seguro porque el Kernel destruye el GameMode ANTES que el NetDriver
        // y despues del bucle ya no se procesan mensajes (igual que el EventHandler del Kernel).
        Driver.SetMoveValidator([this](std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted)
            {
                return ValidateMove(PlayerId, Requested, OutAccepted);
            });
#endif
#ifdef CLIENT
        CreateHud();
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
            // [CAMBIO TANQUES] Antes el servidor ignoraba los mensajes. Ahora atiende las
            // peticiones de los clientes (de momento, disparar), VALIDANDOLAS antes de aplicarlas.
            NetReader Reader(Event.Payload);
            std::uint8_t MessageType = 0;
            if (!Reader.ReadU8(MessageType))
            {
                break;
            }

            // Fire solo es valido por TCP: si llegara por otro canal, se descarta.
            if (MessageType == static_cast<std::uint8_t>(NetMessageType::Fire) && Event.bReliable)
            {
                OnFireRequest(Event.ConnectionId, Reader);
            }
            break;
        }
        default:
            break;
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

            // static_cast del byte al enum para poder usar un switch legible.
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
                break; // Tipo desconocido: se ignora (nunca nos fiamos de lo que llega).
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
    void GameMode::Tick(float DeltaTime)
    {
        MatchClock += DeltaTime;

        // Extra: revancha automatica unos segundos despues del final.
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
        // El id de la conexion es tambien el NetId del tanque y el PlayerId del jugador.
        Players[ConnectionId] = PlayerState{};
        Players[ConnectionId].LastMoveTime = MatchClock;
        const Vector2 SpawnPosition = ChooseSpawnPoint(ConnectionId);

        // En el servidor TODOS los actores son Authority: lo que el servidor dice, es lo cierto.
        SpawnTank(ConnectionId, SpawnPosition, NetRole::Authority);

        // 1) Le decimos al nuevo jugador quien es.
        Driver.SendReliable(ConnectionId, MakeWelcomeMessage(ConnectionId));

        // 2) Le contamos TODO lo que ya existia (incluido su propio tanque): entrada tardia.
        SendFullStateTo(ConnectionId);

        // 3) Avisamos a los DEMAS de que ha llegado uno nuevo (con vida llena y 0 puntos, que
        //    es lo que los clientes suponen por defecto: no hace falta mandarlo).
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            if (Entry.first != ConnectionId)
            {
                Driver.SendReliable(Entry.first, MakeSpawnMessage(ConnectionId, SpawnPosition));
            }
        }

        std::printf("[Server] Jugador %u entra en la partida (%zu en total)\n", static_cast<unsigned>(ConnectionId), Tanks.size());
    }

    void GameMode::SendFullStateTo(std::uint32_t ConnectionId) const
    {
        // Tanques, con su vida y sus puntos actuales.
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            Driver.SendReliable(ConnectionId, MakeSpawnMessage(Entry.first, Entry.second->GetTransform().GetPosition()));
            Driver.SendReliable(ConnectionId, MakeHealthChangedMessage(Entry.first, Entry.second->GetHealth().GetHealth()));

            const std::unordered_map<std::uint32_t, PlayerState>::const_iterator State = Players.find(Entry.first);
            if (State != Players.end())
            {
                Driver.SendReliable(ConnectionId, MakeScoreChangedMessage(Entry.first, State->second.Score));
            }
        }

        // Quien es el rey (despues de los tanques: el cliente necesita el tanque para ponerle la corona).
        Driver.SendReliable(ConnectionId, MakeKingChangedMessage(KingId));

        // Las balas que esten volando ahora mismo.
        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            Driver.SendReliable(ConnectionId, MakeSpawnProjectileMessage(Entry.first, Entry.second->GetOwnerId(), Entry.second->GetTransform().GetPosition()));
        }

        // Si la partida ya acabo, tambien hay que saberlo.
        if (bMatchOver)
        {
            Driver.SendReliable(ConnectionId, MakeMatchOverMessage(WinnerId));
        }
    }

    void GameMode::OnClientDisconnected(std::uint32_t ConnectionId)
    {
        // Sus balas desaparecen con el (asi ninguna bala da puntos a alguien que ya no esta).
        // Primero recogemos los ids y LUEGO borramos: no se debe borrar de un mapa mientras se recorre.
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

        // Si se va el rey, la corona pasa al que mas puntos tenga.
        if (ConnectionId == KingId)
        {
            ChooseKingByScore();
        }

        std::printf("[Server] Jugador %u sale de la partida (%zu restantes)\n", static_cast<unsigned>(ConnectionId), Tanks.size());
    }

    void GameMode::OnFireRequest(std::uint32_t ConnectionId, NetReader& Reader)
    {
        float DirX = 0.0f;
        float DirY = 0.0f;
        if (!Reader.ReadFloat(DirX) || !Reader.ReadFloat(DirY))
        {
            return; // Mensaje truncado.
        }

        // ---- VALIDACION: el servidor no se fia de nada de lo que pide el cliente ----
        if (bMatchOver)
        {
            return;
        }

        // El tirador es el dueno de la CONEXION, nunca un id escrito en el mensaje (asi nadie
        // puede disparar "en nombre" de otro).
        Tank* Shooter = FindTank(ConnectionId);
        const std::unordered_map<std::uint32_t, PlayerState>::iterator State = Players.find(ConnectionId);
        if (Shooter == nullptr || State == Players.end() || Shooter->IsDead())
        {
            return;
        }

        if (State->second.FireCooldown > 0.0f || CountProjectilesOf(ConnectionId) >= GameRules::MaxProjectilesPerPlayer)
        {
            return; // Dispara demasiado rapido o ya tiene todas sus balas en el aire.
        }

        const Vector2 Direction{ DirX, DirY };
        const float LengthSquared = Direction.LengthSquared();
        if (!std::isfinite(DirX) || !std::isfinite(DirY) || LengthSquared < MinAimLengthSquared || LengthSquared > MaxAimLengthSquared)
        {
            return; // Direccion invalida (NaN o no unitaria): un cliente trucado no puede disparar balas "turbo".
        }

        // ---- ACEPTADO: el servidor crea la bala y avisa a todos ----
        const Vector2 UnitDirection = Direction.Normalized();
        const Vector2 MuzzlePosition = Shooter->GetTransform().GetPosition()
            + UnitDirection * (GameRules::TankRadius + GameRules::ProjectileRadius + MuzzleGap);

        const std::uint32_t ProjectileId = NextProjectileId++;
        Projectile* NewProjectile = SpawnProjectileActor(ProjectileId, ConnectionId, MuzzlePosition, NetRole::Authority);
        NewProjectile->EnableServerMovement(*GameArena, UnitDirection * GameRules::ProjectileSpeed);

        State->second.FireCooldown = GameRules::ServerFireCooldown;
        Driver.SendReliable(AllConnections, MakeSpawnProjectileMessage(ProjectileId, ConnectionId, MuzzlePosition));
    }

    bool GameMode::ValidateMove(std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted)
    {
        Tank* PlayerTank = FindTank(PlayerId);
        const std::unordered_map<std::uint32_t, PlayerState>::iterator State = Players.find(PlayerId);
        if (PlayerTank == nullptr || State == Players.end())
        {
            return false;
        }

        PlayerState& Info = State->second;

        // Un tanque caido no se mueve (aunque un cliente trucado lo intente).
        if (PlayerTank->IsDead())
        {
            return false;
        }

        // Tras reaparecer pueden llegar ServerMove VIEJOS (enviados antes de que el cliente
        // recibiera PlayerRespawn). Los ignoramos hasta que llegue uno cerca del punto de aparicion.
        if (Info.bAwaitingRespawnSync)
        {
            if (DistanceSquared(Requested, Info.RespawnPosition) > GameRules::RespawnSyncRadius * GameRules::RespawnSyncRadius)
            {
                return false;
            }
            Info.bAwaitingRespawnSync = false;
        }

        // Velocidad maxima: en "Elapsed" segundos no se puede recorrer mas de MaxDistance.
        const float Elapsed = MatchClock - Info.LastMoveTime;
        Info.LastMoveTime = MatchClock;
        const float MaxDistance = GameRules::TankSpeed * (Elapsed + GameRules::MoveTimeMargin) * GameRules::MoveSpeedTolerance;

        const Vector2 Current = PlayerTank->GetTransform().GetPosition();
        const Vector2 Delta = Requested - Current;
        Vector2 Target = Requested;

        if (Delta.LengthSquared() > MaxDistance * MaxDistance)
        {
            // Demasiado rapido: no lo rechazamos del todo, lo dejamos avanzar SOLO lo permitido.
            Target = Current + Delta.Normalized() * MaxDistance;
            ++Info.MoveCorrections;
            if (Info.MoveCorrections % CorrectionLogInterval == 1)
            {
                std::printf("[Server] Movimiento del jugador %u corregido: va mas rapido de lo permitido\n", static_cast<unsigned>(PlayerId));
            }
        }

        // Y nunca dentro de una pared: el servidor tambien comprueba las colisiones.
        OutAccepted = GameArena->ResolveCircle(Target, GameRules::TankRadius);
        return true;
    }

    void GameMode::UpdatePlayerTimers(float DeltaTime)
    {
        // Con la partida acabada ya no hay cadencias ni reapariciones: el resultado es definitivo.
        if (bMatchOver)
        {
            return;
        }

        // "&" (referencia NO const): vamos a modificar el PlayerState que hay dentro del mapa.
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
                    RespawnPlayer(Entry.first); // No toca el mapa Players: se puede llamar aqui.
                }
            }
        }
    }

    void GameMode::UpdateProjectiles()
    {
        // Como en OnClientDisconnected: primero decidimos que balas sobran y DESPUES las borramos.
        std::vector<std::uint32_t> ToRemove;

        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            const Projectile& Bullet = *Entry.second;

            // Ha rebotado demasiado o lleva mucho tiempo volando.
            if (Bullet.IsExpired())
            {
                ToRemove.push_back(Entry.first);
                continue;
            }

            if (bMatchOver)
            {
                continue; // Con la partida acabada, las balas ya no hacen dano.
            }

            for (const std::pair<const std::uint32_t, Tank*>& TankEntry : Tanks)
            {
                const Tank& Target = *TankEntry.second;
                if (Target.IsDead())
                {
                    continue;
                }

                // Tu propia bala no te da al salir del canon... pero SI despues de rebotar.
                const bool bOwnBullet = (TankEntry.first == Bullet.GetOwnerId());
                if (bOwnBullet && Bullet.GetBounceCount() == 0)
                {
                    continue;
                }

                if (Bullet.GetCollider().Overlaps(Target.GetCollider()))
                {
                    ApplyHit(Bullet.GetOwnerId(), TankEntry.first);
                    ToRemove.push_back(Entry.first);
                    break; // Una bala solo puede dar a un tanque.
                }
            }
        }

        for (const std::uint32_t ProjectileId : ToRemove)
        {
            RemoveProjectileEverywhere(ProjectileId);
        }
    }

    void GameMode::ApplyHit(std::uint32_t ShooterId, std::uint32_t VictimId)
    {
        Tank* Victim = FindTank(VictimId);
        if (Victim == nullptr)
        {
            return;
        }

        // 1) Vida: la decide el servidor y se la cuenta a todos.
        HealthComponent& VictimHealth = Victim->GetHealth();
        const bool bJustDied = VictimHealth.ApplyDamage(GameRules::ProjectileDamage);
        Driver.SendReliable(AllConnections, MakeHealthChangedMessage(VictimId, VictimHealth.GetHealth()));

        if (bJustDied)
        {
            const std::unordered_map<std::uint32_t, PlayerState>::iterator VictimState = Players.find(VictimId);
            if (VictimState != Players.end())
            {
                VictimState->second.RespawnTimer = GameRules::RespawnDelay;
            }
            std::printf("[Server] El jugador %u ha caido (reaparece en %.0f s)\n", static_cast<unsigned>(VictimId), static_cast<double>(GameRules::RespawnDelay));
        }

        // 2) Puntos. Dispararse a uno mismo (por un rebote) quita vida pero no da puntos.
        if (ShooterId == VictimId)
        {
            std::printf("[Server] El jugador %u se ha dado con su propio rebote\n", static_cast<unsigned>(VictimId));
            return;
        }

        if (Players.find(ShooterId) == Players.end())
        {
            return; // El tirador ya se ha desconectado.
        }

        // 3) EL GIRO: dar al rey vale doble y le roba la corona.
        const bool bVictimWasKing = (VictimId == KingId);
        AddScore(ShooterId, bVictimWasKing ? GameRules::KingHitPoints : GameRules::HitPoints);

        if (bVictimWasKing || KingId == GameRules::NoKing)
        {
            SetKing(ShooterId); // El primero en puntuar es coronado; despues, quien golpee al rey.
        }

        // 4) Victoria.
        if (Players[ShooterId].Score >= GameRules::TargetScore)
        {
            EndMatch(ShooterId);
        }
    }

    void GameMode::AddScore(std::uint32_t PlayerId, std::uint16_t Points)
    {
        PlayerState& State = Players[PlayerId];
        State.Score = static_cast<std::uint16_t>(State.Score + Points);
        Driver.SendReliable(AllConnections, MakeScoreChangedMessage(PlayerId, State.Score));
        std::printf("[Server] Jugador %u: %u puntos\n", static_cast<unsigned>(PlayerId), static_cast<unsigned>(State.Score));
    }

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

    void GameMode::ChooseKingByScore()
    {
        std::uint32_t BestPlayer = GameRules::NoKing;
        std::uint16_t BestScore = 0;

        for (const std::pair<const std::uint32_t, PlayerState>& Entry : Players)
        {
            // ">" estricto y, si empatan, el id mas bajo: asi el resultado no depende del orden
            // (que en un unordered_map no esta garantizado).
            const bool bBetter = Entry.second.Score > BestScore
                || (Entry.second.Score == BestScore && BestScore > 0 && Entry.first < BestPlayer);
            if (bBetter)
            {
                BestPlayer = Entry.first;
                BestScore = Entry.second.Score;
            }
        }

        // Nadie tiene puntos: no hay rey (y KingId puede seguir siendo el del que se fue).
        if (BestPlayer == GameRules::NoKing)
        {
            KingId = GameRules::NoKing;
            Driver.SendReliable(AllConnections, MakeKingChangedMessage(KingId));
            return;
        }

        SetKing(BestPlayer);
    }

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

        // Hasta que su cliente se entere, se ignoran sus ServerMove viejos (ver ValidateMove).
        const std::unordered_map<std::uint32_t, PlayerState>::iterator State = Players.find(PlayerId);
        if (State != Players.end())
        {
            State->second.RespawnTimer = 0.0f;
            State->second.bAwaitingRespawnSync = true;
            State->second.RespawnPosition = SpawnPosition;
            State->second.LastMoveTime = MatchClock;
        }

        // Hay que AVISAR al dueno: su cliente ignora el WorldState para su propio tanque
        // (AutonomousProxy) y, si no lo supiera, su siguiente ServerMove desharia el cambio.
        Driver.SendReliable(AllConnections, MakePlayerRespawnMessage(PlayerId, SpawnPosition));
        std::printf("[Server] El jugador %u reaparece\n", static_cast<unsigned>(PlayerId));
    }

    void GameMode::EndMatch(std::uint32_t InWinnerId)
    {
        bMatchOver = true;
        WinnerId = InWinnerId;
        RestartTimer = GameRules::RestartDelay;
        Driver.SendReliable(AllConnections, MakeMatchOverMessage(WinnerId));
        std::printf("[Server] *** FIN DE LA PARTIDA: gana el jugador %u (revancha en %.0f s) ***\n",
            static_cast<unsigned>(WinnerId), static_cast<double>(GameRules::RestartDelay));
    }

    void GameMode::RestartMatch()
    {
        // 1) Primero el aviso: asi los clientes salen del "fin de partida" ANTES de recibir el
        //    resto (TCP garantiza que los mensajes llegan en este mismo orden).
        bMatchOver = false;
        WinnerId = 0;
        Driver.SendReliable(AllConnections, MakeMatchRestartMessage());

        // 2) Fuera las balas que quedaran en el aire.
        std::vector<std::uint32_t> AllProjectiles;
        for (const std::pair<const std::uint32_t, Projectile*>& Entry : Projectiles)
        {
            AllProjectiles.push_back(Entry.first);
        }
        for (const std::uint32_t ProjectileId : AllProjectiles)
        {
            RemoveProjectileEverywhere(ProjectileId);
        }

        // 3) Nadie es rey y todos vuelven a 0 puntos.
        KingId = GameRules::NoKing;
        Driver.SendReliable(AllConnections, MakeKingChangedMessage(KingId));

        for (std::pair<const std::uint32_t, PlayerState>& Entry : Players)
        {
            Entry.second.Score = 0;
            Entry.second.FireCooldown = 0.0f;
            Driver.SendReliable(AllConnections, MakeScoreChangedMessage(Entry.first, Entry.second.Score));
        }

        // 4) Todos reaparecen con la vida llena (RespawnPlayer no modifica el mapa Tanks).
        for (const std::pair<const std::uint32_t, Tank*>& Entry : Tanks)
        {
            RespawnPlayer(Entry.first);
        }

        std::printf("[Server] *** REVANCHA: empieza una nueva partida ***\n");
    }

    void GameMode::RemoveProjectileEverywhere(std::uint32_t NetId)
    {
        DestroyProjectile(NetId);
        Driver.SendReliable(AllConnections, MakeDestroyMessage(NetId));
    }

    Vector2 GameMode::ChooseSpawnPoint(std::uint32_t PlayerId) const
    {
        // Elegimos la esquina MAS LEJANA a los demas tanques vivos (para no aparecer en la cara
        // de nadie). Si no hay nadie, una esquina segun el id del jugador.
        const std::array<Vector2, 4>& SpawnPoints = GameArena->GetSpawnPoints();
        std::size_t BestIndex = (PlayerId - 1) % SpawnPoints.size();
        float BestDistance = -1.0f; // Cualquier distancia real (>= 0) la supera.

        for (std::size_t Index = 0; Index < SpawnPoints.size(); ++Index)
        {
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
        RefreshHud();
    }

    void GameMode::OnSpawnActor(NetReader& Reader)
    {
        std::uint32_t NetId = 0;
        Vector2 Position;
        if (!Reader.ReadU32(NetId) || !Reader.ReadFloat(Position.X) || !Reader.ReadFloat(Position.Y))
        {
            return;
        }

        // Idempotente: si ya existe, se ignora. Un mensaje que puede repetirse no debe crear
        // dos copias del mismo actor.
        if (FindTank(NetId) != nullptr)
        {
            return;
        }

        if (NetId == Driver.GetLocalPlayerId())
        {
            // Mi tanque. AutonomousProxy: lo muevo YO (PlayerController) y el servidor me sigue.
            Tank* LocalTank = SpawnTank(NetId, Position, NetRole::AutonomousProxy);
            LocalController = GameScene.GetRoot().AddChild(
                std::make_unique<PlayerController>(*LocalTank, *GameArena, Driver, GameRules::TankSpeed));
        }
        else
        {
            // Tanque de otro jugador. SimulatedProxy: solo reproduce lo que el servidor dice.
            SpawnTank(NetId, Position, NetRole::SimulatedProxy);
        }

        // try_emplace solo inserta si no existia (los puntos reales llegaran con ScoreChanged).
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

        // [CAMBIO TANQUES] DestroyActor sirve para tanques Y balas (sus NetId no se solapan).
        if (Projectiles.find(NetId) != Projectiles.end())
        {
            DestroyProjectile(NetId);
            return;
        }

        // Nunca destruimos NUESTRO tanque por orden de la red: el PlayerController guarda una
        // referencia a el y quedaria colgando.
        if (NetId == Driver.GetLocalPlayerId())
        {
            return;
        }

        // Si era el rey, su corona (hija suya) se destruye con el: olvidamos el puntero ANTES
        // para no quedarnos apuntando a memoria liberada.
        if (NetId == KingId)
        {
            CurrentCrown = nullptr;
        }

        DestroyTank(NetId);
        Scores.erase(NetId);
        std::printf("[Client] El jugador %u se ha ido\n", static_cast<unsigned>(NetId));
        RefreshHud();
    }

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
            return; // Idempotente.
        }

        // El cliente NO simula la bala (no llama a EnableServerMovement): solo la dibuja donde
        // diga el servidor.
        SpawnProjectileActor(NetId, OwnerId, Position, NetRole::SimulatedProxy);
    }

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
            PlayerTank->ShowAsDefeated(); // Tras el final, los perdedores siguen grises.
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

        // Teletransporte (ver Tank::TeleportTo). En MI tanque esto es lo que manda: el servidor
        // me ha movido y mi siguiente ServerMove ya saldra desde aqui.
        PlayerTank->GetHealth().ResetHealth();
        PlayerTank->TeleportTo(Position, GameArena->GetCenter());
        PlayerTank->RefreshHealthVisuals();

        if (GameHud != nullptr && PlayerId == Driver.GetLocalPlayerId() && !bMatchOver)
        {
            GameHud->SetCenterMessage(""); // Fuera el "te han dado".
        }
    }

    void GameMode::OnMatchOver(NetReader& Reader)
    {
        std::uint32_t InWinnerId = 0;
        if (!Reader.ReadU32(InWinnerId))
        {
            return;
        }

        bMatchOver = true;
        WinnerId = InWinnerId;

        // Resultado visible para todos: los perdedores se quedan grises.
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

    void GameMode::OnMatchRestart()
    {
        bMatchOver = false;
        WinnerId = 0;

        // Todos recuperan su color (los PlayerRespawn que vienen detras les llenan la vida).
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

    void GameMode::MoveCrownTo(std::uint32_t NewKingId)
    {
        // Quitamos la corona del rey anterior (RemoveChild la destruye).
        if (CurrentCrown != nullptr)
        {
            if (Actor* OldKing = CurrentCrown->GetParent())
            {
                OldKing->RemoveChild(CurrentCrown);
            }
            CurrentCrown = nullptr;
        }

        KingId = NewKingId;

        // Y creamos una nueva colgando del tanque del rey nuevo (hija: le sigue a todas partes).
        if (Tank* NewKing = FindTank(NewKingId))
        {
            CurrentCrown = NewKing->AddChild(std::make_unique<Crown>(GameRules::TankRadius));
        }
    }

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

    void GameMode::CreateHud()
    {
        // make_shared: la fuente sera COMPARTIDA por todos los textos del HUD (ver TextRenderComponent).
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

        // Sin fuente el juego sigue funcionando: el marcador se ve en la consola.
        std::printf("[Client] No se encontro la fuente del HUD (Assets/): marcador solo por consola\n");
    }

    void GameMode::RefreshHud()
    {
        if (GameHud == nullptr)
        {
            return;
        }

        const std::uint32_t LocalId = Driver.GetLocalPlayerId();

        // Marcador: "Meta 10   |   J1: 3 (rey)    J2: 1 (tu)"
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

        GameHud->SetInfoLine(LocalId == 0
            ? "Conectando con el servidor..."
            : "Eres el jugador " + std::to_string(LocalId) + "   |   WASD / flechas: mover   |   Espacio: disparar   |   Dar al rey vale doble");
    }
#endif

    // =========================================================================================
    //  COMUN
    // =========================================================================================

    Tank* GameMode::SpawnTank(std::uint32_t NetId, const Vector2& Position, NetRole Role)
    {
        std::unique_ptr<Tank> NewTank = std::make_unique<Tank>("Player" + std::to_string(NetId), GetPlayerColor(NetId));

        NewTank->SetNetId(NetId);
        NewTank->SetNetRole(Role);

        // Al aparecer, el canon mira hacia el centro de la arena (igual en todas las maquinas).
        NewTank->TeleportTo(Position, GameArena->GetCenter());

        Tank* RawPointer = GameScene.GetRoot().AddChild(std::move(NewTank));
        Tanks[NetId] = RawPointer;
        Driver.RegisterReplicatedActor(*RawPointer);
        return RawPointer;
    }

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

    Projectile* GameMode::SpawnProjectileActor(std::uint32_t NetId, std::uint32_t OwnerId, const Vector2& Position, NetRole Role)
    {
        std::unique_ptr<Projectile> NewProjectile = std::make_unique<Projectile>(OwnerId, GetPlayerColor(OwnerId));

        NewProjectile->SetNetId(NetId);
        NewProjectile->SetNetRole(Role);
        NewProjectile->GetTransform().SetPosition(Position);
        NewProjectile->SetReplicatedPosition(Position);

        Projectile* RawPointer = GameScene.GetRoot().AddChild(std::move(NewProjectile));
        Projectiles[NetId] = RawPointer;

        // Registrada: su posicion viaja en el WorldState (UDP) igual que la de los tanques.
        Driver.RegisterReplicatedActor(*RawPointer);
        return RawPointer;
    }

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

    Tank* GameMode::FindTank(std::uint32_t NetId) const
    {
        const std::unordered_map<std::uint32_t, Tank*>::const_iterator Found = Tanks.find(NetId);
        return (Found != Tanks.end()) ? Found->second : nullptr;
    }
}
