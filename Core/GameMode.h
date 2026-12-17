#pragma once

#include "Core/Net/NetConfig.h"
#include "Core/Net/NetTypes.h"
#include "Core/Vector2.h"

#include <unordered_map>

namespace Engine
{
    // Forward declarations: en el .h solo usamos REFERENCIAS y PUNTEROS a estas clases.
    class Character;
    class NetDriver;
    class NetReader;
    class Scene;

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
    class GameMode
    {
    public:
        // El GameMode NO posee ni la Scene ni el NetDriver (los posee el Kernel): guarda referencias.
        GameMode(Scene& InScene, NetDriver& InNetDriver);

        // Punto de entrada: el NetDriver nos pasa aqui los eventos de red (ver Kernel).
        void HandleNetEvent(const NetEvent& Event);

    private:
#ifdef SERVER
        void OnClientConnected(std::uint32_t ConnectionId);    // En Unreal: AGameModeBase::PostLogin
        void OnClientDisconnected(std::uint32_t ConnectionId); // En Unreal: AGameModeBase::Logout
#endif
#ifdef CLIENT
        void OnWelcome(NetReader& Reader);
        void OnSpawnActor(NetReader& Reader);
        void OnDestroyActor(NetReader& Reader);
        void OnPlayerFired(NetReader& Reader);
#endif

        // Crea un Character, lo cuelga de la escena y lo registra para replicarse.
        Character* SpawnCharacter(std::uint32_t NetId, const Vector2& Position, NetRole Role);
        void DestroyCharacter(std::uint32_t NetId);

        Scene& GameScene;
        NetDriver& Driver;

        // Punteros NO propietarios: los Character los posee el arbol de la escena.
        std::unordered_map<std::uint32_t, Character*> Characters;
    };
}
