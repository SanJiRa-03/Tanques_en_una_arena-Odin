#pragma once

#include "Core/Net/NetConfig.h"
#include "Core/Net/NetTypes.h"
#include "Core/Vector2.h"
#include "Game/GameRules.h" //[CAMBIO TANQUES] Para iniciar KingId y NextProjectileId con las constantes del juego.

#include <cstdint>
#include <map>
#include <unordered_map>

namespace Engine
{
    // Forward declarations: en el .h solo usamos REFERENCIAS y PUNTEROS a estas clases.
    //[CAMBIO TANQUES] Character ya no hace falta aquí; ahora trabajo con tanques, balas, la Arena, la corona, el HUD y el PlayerController.
    class Arena;
    class Crown;
    class Hud;
    class NetDriver;
    class NetReader;
    class PlayerController;
    class Projectile;
    class Scene;
    class Tank;

    // Las "reglas de la partida" (equivale, muy simplificado, al AGameModeBase de Unreal):
    // decide QUE pasa cuando un jugador entra o sale y crea/destruye sus personajes.
    //
    // Reparto de responsabilidades (igual que en Unreal):
    //   - NetDriver: transporte y replicacion de POSICIONES (bytes, hilos, sockets).
    //   - GameMode:  logica de SESION (quien entra, que se crea, a quien se le avisa).
    //
    // Flujo para que dos jugadores se vean:
    //
    //   SERVIDOR                                         CLIENTE
    //   --------                                         -------
    //   (acepta la conexion) -> evento Connected
    //   OnClientConnected:
    //     crea el Character (Authority)
    //     TCP  Welcome(PlayerId)  -------------------->  OnWelcome: "soy el jugador N"
    //     TCP  SpawnActor(...) por cada jugador  ----->  OnSpawnActor: crea una COPIA local
    //     TCP  SpawnActor(nuevo) a todos  ------------>      el mio -> AutonomousProxy + PlayerController
    //                                                       los demas -> SimulatedProxy
    //   Cada ~33 ms (NetDriver::TickFlush):
    //     UDP <------------ ServerMove(mi pos) --------  el cliente informa de SU posicion
    //     UDP WorldState(todas las pos) --------------->  el cliente mueve las copias ajenas
    //
    //   (se cae la conexion) -> evento Disconnected
    //   OnClientDisconnected: destruye el Character
    //     TCP  DestroyActor ------------------------->  OnDestroyActor: borra la copia
    //
    //[CAMBIO TANQUES] Ahora el GameMode también lleva las reglas del juego: disparos, impactos, vida, puntos, el rey, la reaparición, el final y la revancha. Las puse aquí porque, como dice el enunciado, los actores no tienen acceso al NetDriver y este es el único sitio que ve a la vez la escena y la red.
    //Todo lo decide el servidor, en los bloques #ifdef SERVER. Los clientes solo piden (Fire) y luego aplican lo que les cuenta el servidor (#ifdef CLIENT). Un cliente nunca decide que ha acertado, puntuado o ganado.
    //Un disparo va así: el cliente manda Fire(dir) por TCP -> el servidor lo valida y crea el Projectile (Authority) -> TCP SpawnProjectile a todos, que crean su copia (SimulatedProxy).
    //Luego el servidor mueve y hace rebotar la bala cada frame y su posición va por UDP en el WorldState. Si toca un tanque: HealthChanged, ScoreChanged y KingChanged por TCP, y DestroyActor para quitar la bala.
    class GameMode
    {
    public:
        // El GameMode NO posee ni la Scene ni el NetDriver (los posee el Kernel): guarda referencias.
        //[CAMBIO TANQUES] Lo que sí crea es la Arena (la cuelga de la escena, que pasa a ser su dueña).
        GameMode(Scene& InScene, NetDriver& InNetDriver);

        //[CAMBIO TANQUES] El validador del NetDriver y los actores apuntan a este GameMode, así que prohíbo copiarlo con = delete, como hace Actor en el proyecto base.
        GameMode(const GameMode&) = delete;
        GameMode& operator=(const GameMode&) = delete;

        // Punto de entrada: el NetDriver nos pasa aqui los eventos de red (ver Kernel).
        void HandleNetEvent(const NetEvent& Event);

#ifdef SERVER
        //[CAMBIO TANQUES] Las reglas que van con el tiempo (cadencias, reapariciones, impactos y revancha).
        //La llama el Kernel después del Tick de la escena, así puedo crear y destruir actores sin estar en mitad del recorrido del árbol.
        void Tick(float DeltaTime);
#endif

    private:
#ifdef SERVER
        //[CAMBIO TANQUES] Datos de cada jugador que solo conoce el servidor. Es un struct sencillo porque solo agrupa datos.
        struct PlayerState
        {
            std::uint16_t Score = 0;
            float FireCooldown = 0.0f; //Segundos para poder volver a disparar.
            float RespawnTimer = 0.0f; //Segundos para reaparecer (si está caído).

            //Para validar el movimiento (extra):
            float LastMoveTime = 0.0f; //MatchClock del último ServerMove aceptado, para saber cuánto tiempo ha pasado.
            bool bAwaitingRespawnSync = false; //true después de reaparecer, hasta que el cliente se entera de que le he movido.
            Vector2 RespawnPosition;
            int MoveCorrections = 0; //Cuántas veces le he frenado (solo para el mensaje de la consola).
        };

        void OnClientConnected(std::uint32_t ConnectionId);    // En Unreal: AGameModeBase::PostLogin
        void OnClientDisconnected(std::uint32_t ConnectionId); // En Unreal: AGameModeBase::Logout
        void OnFireRequest(std::uint32_t ConnectionId, NetReader& Reader); //[CAMBIO TANQUES] Un cliente pide disparar.

        //[CAMBIO TANQUES] Extra: el NetDriver me pregunta por cada ServerMove antes de aplicarlo (ver NetDriver::MoveValidator).
        bool ValidateMove(std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted);

        //[CAMBIO TANQUES] Entrada tardía: le cuenta a un cliente nuevo cómo va la partida. Es const porque solo lee y envía.
        void SendFullStateTo(std::uint32_t ConnectionId) const;

        //[CAMBIO TANQUES] Las reglas del juego, cada una en una función corta.
        void UpdatePlayerTimers(float DeltaTime);
        void UpdateProjectiles();
        void ApplyHit(std::uint32_t ShooterId, std::uint32_t VictimId);
        void AddScore(std::uint32_t PlayerId, std::uint16_t Points);
        void SetKing(std::uint32_t NewKingId);
        void ChooseKingByScore();
        void RespawnPlayer(std::uint32_t PlayerId);
        void EndMatch(std::uint32_t InWinnerId);
        void RestartMatch(); //Extra: revancha automática.
        void RemoveProjectileEverywhere(std::uint32_t NetId);

        Vector2 ChooseSpawnPoint(std::uint32_t PlayerId) const;
        int CountProjectilesOf(std::uint32_t OwnerId) const;
#endif
#ifdef CLIENT
        void OnWelcome(NetReader& Reader);
        void OnSpawnActor(NetReader& Reader);
        void OnDestroyActor(NetReader& Reader);
        //[CAMBIO TANQUES] Un On... por cada mensaje nuevo del servidor, como los que ya había en el proyecto base.
        void OnSpawnProjectile(NetReader& Reader);
        void OnHealthChanged(NetReader& Reader);
        void OnScoreChanged(NetReader& Reader);
        void OnKingChanged(NetReader& Reader);
        void OnPlayerRespawn(NetReader& Reader);
        void OnMatchOver(NetReader& Reader);
        void OnMatchRestart();

        void MoveCrownTo(std::uint32_t NewKingId);
        void PrintScoreboard() const;

        //[CAMBIO TANQUES] Extra de texto en pantalla: crea el HUD si encuentra la fuente y lo va actualizando.
        void CreateHud();
        void RefreshHud();
#endif

        // Crea un Character, lo cuelga de la escena y lo registra para replicarse.
        //[CAMBIO TANQUES] Ahora SpawnTank hace esto con un Tank (que es un Character) y SpawnProjectileActor con una bala. Se usan en servidor y cliente.
        //Registro al crear y desregistro antes de destruir, así el NetDriver nunca se queda con un puntero colgando.
        Tank* SpawnTank(std::uint32_t NetId, const Vector2& Position, NetRole Role);
        void DestroyTank(std::uint32_t NetId);
        Projectile* SpawnProjectileActor(std::uint32_t NetId, std::uint32_t OwnerId, const Vector2& Position, NetRole Role);
        void DestroyProjectile(std::uint32_t NetId);

        //[CAMBIO TANQUES] Devuelve nullptr si ese tanque no existe (por eso es puntero y no referencia).
        Tank* FindTank(std::uint32_t NetId) const;

        Scene& GameScene;
        NetDriver& Driver;

        //[CAMBIO TANQUES] Puntero que no es dueño: la Arena es del árbol de escena. Es puntero y no referencia porque la asigno en el cuerpo del constructor, después de crearla.
        Arena* GameArena = nullptr;

        // Punteros NO propietarios: los Character los posee el arbol de la escena.
        //[CAMBIO TANQUES] Ahora tengo dos mapas, uno de tanques y otro de balas, con la misma idea: son del árbol de escena y aquí solo los busco por su NetId.
        std::unordered_map<std::uint32_t, Tank*> Tanks;
        std::unordered_map<std::uint32_t, Projectile*> Projectiles;

        //[CAMBIO TANQUES] Cómo va la partida: el servidor lo decide y los clientes guardan una copia.
        std::uint32_t KingId = GameRules::NoKing;
        std::uint32_t WinnerId = 0;
        bool bMatchOver = false;

#ifdef SERVER
        std::unordered_map<std::uint32_t, PlayerState> Players;
        std::uint32_t NextProjectileId = GameRules::FirstProjectileNetId;
        float MatchClock = 0.0f; //Segundos que lleva el servidor en marcha (para medir velocidades en ValidateMove).
        float RestartTimer = 0.0f; //Cuenta atrás para la revancha.
#endif
#ifdef CLIENT
        //std::map (ordenado por id) y no unordered_map, para que el marcador salga siempre en el mismo orden.
        std::map<std::uint32_t, std::uint16_t> Scores;

        //Punteros que no son dueños:
        //La corona es del tanque del rey (es su hija). Si ese tanque se destruye la corona se va con él, por eso la pongo antes a nullptr (ver OnDestroyActor).
        Crown* CurrentCrown = nullptr;
        //El PlayerController es de la escena y vive toda la partida.
        PlayerController* LocalController = nullptr;
        //Vale nullptr si no se encontró la fuente; entonces el marcador va solo por consola.
        Hud* GameHud = nullptr;
#endif
    };
}
