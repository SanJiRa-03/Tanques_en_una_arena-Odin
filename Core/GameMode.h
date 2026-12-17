#pragma once

#include "Core/Net/NetConfig.h"
#include "Core/Net/NetTypes.h"
#include "Core/Vector2.h"
#include "Game/GameRules.h"

#include <cstdint>
#include <map>
#include <unordered_map>

namespace Engine
{
    // Forward declarations: en el .h solo usamos REFERENCIAS y PUNTEROS a estas clases.
    class Arena;
    class Crown;
    class Hud;
    class NetDriver;
    class NetReader;
    class PlayerController;
    class Projectile;
    class Scene;
    class Tank;

    // Las "reglas de la partida" (equivale, muy simplificado, al AGameModeBase de Unreal).
    //
    // Reparto de responsabilidades:
    //   - NetDriver: transporte y replicacion de POSICIONES (bytes, hilos, sockets).
    //   - GameMode:  reglas del juego y de la sesion (quien entra/sale, disparos, impactos,
    //                vida, puntos, rey, reaparicion, fin de partida).
    //   - Actores y componentes: cada uno su parte (dibujarse, moverse, rebotar...).
    //
    // [CAMBIO TANQUES] AUTORIDAD: todas las decisiones de juego se toman en el SERVIDOR, dentro
    // de esta clase (bloques #ifdef SERVER). Los clientes solo PIDEN (Fire) y luego APLICAN lo
    // que el servidor les cuenta (bloques #ifdef CLIENT). Un cliente nunca decide que ha
    // acertado, que ha puntuado o que ha ganado.
    //
    // Flujo de un disparo:
    //
    //   CLIENTE (tirador)              SERVIDOR                          TODOS LOS CLIENTES
    //   Espacio -> TCP Fire(dir) --->  valida (vivo, cadencia, balas)
    //                                  crea Projectile (Authority)
    //                                  TCP SpawnProjectile ------------> crean su copia (SimulatedProxy)
    //                                  cada frame: mueve + rebota
    //                                  UDP WorldState (posiciones) ----> suavizan la posicion
    //                                  toca un tanque? -> vida/puntos
    //                                  TCP HealthChanged/ScoreChanged -> barra de vida, marcador
    //                                  TCP DestroyActor(bala) ---------> borran la bala
    class GameMode
    {
    public:
        // El GameMode NO posee ni la Scene ni el NetDriver (los posee el Kernel): guarda
        // referencias. SI crea la Arena (la cuelga de la escena, que pasa a ser su duena).
        GameMode(Scene& InScene, NetDriver& InNetDriver);

        // Clase con identidad (actores y mensajes apuntan a "este" GameMode): copia prohibida.
        GameMode(const GameMode&) = delete;
        GameMode& operator=(const GameMode&) = delete;

        // Punto de entrada: el NetDriver nos pasa aqui los eventos de red (ver Kernel).
        void HandleNetEvent(const NetEvent& Event);

#ifdef SERVER
        // [CAMBIO TANQUES] Reglas que avanzan con el tiempo (cadencias, reapariciones, impactos
        // de las balas). La llama el Kernel DESPUES del Tick de la escena: asi podemos crear y
        // destruir actores con seguridad, sin estar en mitad del recorrido del arbol.
        void Tick(float DeltaTime);
#endif

    private:
#ifdef SERVER
        // Datos de cada jugador que solo conoce el servidor. Struct simple (agregado).
        struct PlayerState
        {
            std::uint16_t Score = 0;
            float FireCooldown = 0.0f;  // segundos hasta poder volver a disparar
            float RespawnTimer = 0.0f;  // segundos hasta reaparecer (si esta caido)

            // Validacion del movimiento (extra):
            float LastMoveTime = 0.0f;         // MatchClock del ultimo ServerMove aceptado
            bool bAwaitingRespawnSync = false; // tras reaparecer, hasta que el cliente se entere
            Vector2 RespawnPosition;
            int MoveCorrections = 0;           // cuantas veces le hemos frenado (para el log)
        };

        void OnClientConnected(std::uint32_t ConnectionId);    // En Unreal: AGameModeBase::PostLogin
        void OnClientDisconnected(std::uint32_t ConnectionId); // En Unreal: AGameModeBase::Logout
        void OnFireRequest(std::uint32_t ConnectionId, NetReader& Reader);

        // Extra: el NetDriver nos pregunta por cada ServerMove (ver NetDriver::MoveValidator).
        bool ValidateMove(std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted);

        // Entrada tardia: cuenta a un cliente nuevo TODO el estado actual de la partida.
        void SendFullStateTo(std::uint32_t ConnectionId) const;

        void UpdatePlayerTimers(float DeltaTime);
        void UpdateProjectiles();
        void ApplyHit(std::uint32_t ShooterId, std::uint32_t VictimId);
        void AddScore(std::uint32_t PlayerId, std::uint16_t Points);
        void SetKing(std::uint32_t NewKingId);
        void ChooseKingByScore();
        void RespawnPlayer(std::uint32_t PlayerId);
        void EndMatch(std::uint32_t InWinnerId);
        void RestartMatch(); // Extra: revancha automatica
        void RemoveProjectileEverywhere(std::uint32_t NetId);

        Vector2 ChooseSpawnPoint(std::uint32_t PlayerId) const;
        int CountProjectilesOf(std::uint32_t OwnerId) const;
#endif
#ifdef CLIENT
        void OnWelcome(NetReader& Reader);
        void OnSpawnActor(NetReader& Reader);
        void OnDestroyActor(NetReader& Reader);
        void OnSpawnProjectile(NetReader& Reader);
        void OnHealthChanged(NetReader& Reader);
        void OnScoreChanged(NetReader& Reader);
        void OnKingChanged(NetReader& Reader);
        void OnPlayerRespawn(NetReader& Reader);
        void OnMatchOver(NetReader& Reader);
        void OnMatchRestart();

        void MoveCrownTo(std::uint32_t NewKingId);
        void PrintScoreboard() const;

        // Extra "texto en pantalla": crea el HUD si encuentra la fuente y lo mantiene al dia.
        void CreateHud();
        void RefreshHud();
#endif

        // Comun (servidor y cliente): crear/destruir actores replicados y registrarlos en el
        // NetDriver. Registrar al crear y DESREGISTRAR antes de destruir: asi el NetDriver
        // nunca se queda con un puntero colgante.
        Tank* SpawnTank(std::uint32_t NetId, const Vector2& Position, NetRole Role);
        void DestroyTank(std::uint32_t NetId);
        Projectile* SpawnProjectileActor(std::uint32_t NetId, std::uint32_t OwnerId, const Vector2& Position, NetRole Role);
        void DestroyProjectile(std::uint32_t NetId);

        // nullptr si no existe ese tanque (por eso puntero y no referencia).
        Tank* FindTank(std::uint32_t NetId) const;

        Scene& GameScene;
        NetDriver& Driver;

        // Raw pointer NO propietario: la Arena la posee el arbol de escena. Puntero (y no
        // referencia) porque se asigna en el CUERPO del constructor, despues de crearla.
        Arena* GameArena = nullptr;

        // Punteros NO propietarios: los tanques y las balas los posee el arbol de la escena.
        std::unordered_map<std::uint32_t, Tank*> Tanks;
        std::unordered_map<std::uint32_t, Projectile*> Projectiles;

        // Estado de la partida (el servidor lo decide; los clientes guardan una copia).
        std::uint32_t KingId = GameRules::NoKing;
        std::uint32_t WinnerId = 0;
        bool bMatchOver = false;

#ifdef SERVER
        std::unordered_map<std::uint32_t, PlayerState> Players;
        std::uint32_t NextProjectileId = GameRules::FirstProjectileNetId;
        float MatchClock = 0.0f;   // segundos de servidor transcurridos (para medir velocidades)
        float RestartTimer = 0.0f; // cuenta atras de la revancha tras el final
#endif
#ifdef CLIENT
        // std::map (ordenado por id) para imprimir el marcador siempre en el mismo orden.
        std::map<std::uint32_t, std::uint16_t> Scores;

        // Raw pointers NO propietarios:
        // - la corona la posee el tanque del rey (es su hija). Si ese tanque se destruye, la
        //   corona muere con el: por eso la ponemos a nullptr ANTES (ver OnDestroyActor).
        // - el PlayerController lo posee la escena y vive toda la partida.
        Crown* CurrentCrown = nullptr;
        PlayerController* LocalController = nullptr;
        // nullptr si no se encontro la fuente: entonces el marcador va solo por consola.
        Hud* GameHud = nullptr;
#endif
    };
}
