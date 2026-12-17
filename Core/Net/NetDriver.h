#pragma once

#include "Core/Net/NetConfig.h"
#include "Core/Net/ConcurrentQueue.h"
#include "Core/Net/NetTypes.h"
#include "Core/Net/Sockets/SocketTypes.h"
#include "Core/Net/Sockets/TcpSocket.h"
#include "Core/Net/Sockets/UdpSocket.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread> // std::jthread
#include <unordered_map>
#include <vector>

namespace Engine
{
    // Forward declarations: Actor solo se usa por PUNTERO (registro de actores replicados) y
    // NetReader solo por REFERENCIA en parametros. No hace falta conocer sus definiciones aqui.
    class Actor;
    class NetReader;
    struct Vector2; //[CAMBIO TANQUES] Declaro Vector2 porque el MoveValidator solo lo usa por referencia.

    // ===========================================================================================
    // NetDriver: el "gestor de red" del motor (equivale, muy simplificado, a UNetDriver de Unreal).
    //
    //  HILOS Y SINCRONIZACION (la parte importante)
    //  --------------------------------------------
    //  El juego corre en el HILO PRINCIPAL (Kernel::Run). Hablar con la red puede tardar o
    //  bloquear, asi que NUNCA se hace en ese hilo. El NetDriver crea dos hilos propios:
    //
    //    ReceiveThread: vigila los sockets (UDP, y TCP) y convierte lo recibido en NetEvent.
    //    SendThread:    duerme hasta que hay mensajes por enviar y los escribe en los sockets.
    //
    //                    IncomingQueue                         OutgoingQueue
    //   ReceiveThread ==================> Hilo principal ==================> SendThread
    //                (ConcurrentQueue)    (TickDispatch ... TickFlush)    (ConcurrentQueue)
    //
    //  Los hilos NUNCA comparten estado del juego (actores, escena): solo se pasan mensajes por
    //  las dos colas concurrentes. Es la regla de oro: lo que no se comparte no necesita
    //  candados. Lo unico compartido de verdad es:
    //    - las colas            -> protegidas por su propio mutex (ver ConcurrentQueue)
    //    - la tabla Connections -> protegida por ConnectionsMutex
    //    - LocalPlayerId        -> std::atomic (lectura/escritura segura sin mutex)
    //
    //  UN FRAME DE RED EN EL HILO PRINCIPAL (ver Kernel::Run)
    //  ------------------------------------------------------
    //    1. TickDispatch(): saca de IncomingQueue todo lo llegado y lo aplica / reparte.
    //    ...    input, tick del mundo, render ...
    //    N. TickFlush():    replica el estado del mundo y entrega los mensajes al SendThread.
    //  (Mismos nombres que en Unreal: TickDispatch lee, TickFlush escribe.)
    // ===========================================================================================
    class NetDriver
    {
    public:
        // Quien recibe los eventos que el NetDriver no consume por si mismo (conectado,
        // desconectado, spawn...). Hoy lo es el GameMode. std::function guarda "cualquier cosa
        // invocable" con esa firma (lambda, funcion, metodo...).
        using NetEventHandler = std::function<void(const NetEvent&)>;

        //[CAMBIO TANQUES] Quién decide si un ServerMove (la posición que manda un cliente) vale. Recibe el jugador y la posición, y devuelve false para tirarla o true con la posición aceptada (quizás corregida) en OutAccepted.
        //Lo hice con un std::function, como el NetEventHandler de arriba, para que el NetDriver siga siendo solo transporte y las reglas se queden en el GameMode.
        using MoveValidator = std::function<bool(std::uint32_t PlayerId, const Vector2& Requested, Vector2& OutAccepted)>;

        NetDriver();

        // Para los hilos y cierra los sockets. Definido en el .cpp.
        ~NetDriver();

        // Tiene hilos, sockets y un mutex (que no se pueden copiar): copia prohibida.
        NetDriver(const NetDriver&) = delete;
        NetDriver& operator=(const NetDriver&) = delete;

        // La inicializacion depende de la configuracion: el .exe del servidor no tiene
        // InitAsClient, y el del cliente no tiene InitAsServer.
#ifdef SERVER
        // Abre UDP y TCP en el puerto indicado y arranca los hilos.
        bool InitAsServer(std::uint16_t Port);
#endif
#ifdef CLIENT
        // Prepara UDP y arranca los hilos; el ReceiveThread se conecta por TCP sin bloquear el juego.
        bool InitAsClient(const std::string& ServerHost, std::uint16_t ServerPort);

        // El servidor nos dice quienes somos (mensaje Welcome). Lo escribe el hilo principal
        // y lo lee el SendThread: por eso es atomico.
        void SetLocalPlayerId(std::uint32_t PlayerId);
        std::uint32_t GetLocalPlayerId() const;
#endif

        void Shutdown();
        bool IsRunning() const;

        void SetEventHandler(NetEventHandler InHandler);
#ifdef SERVER
        void SetMoveValidator(MoveValidator InValidator); //[CAMBIO TANQUES] Lo llama el GameMode del servidor al crearse.
#endif

        // --- Llamadas del hilo principal, una por frame -----------------------------------

        // PRIMER paso del frame: vacia IncomingQueue. Los mensajes de replicacion (posiciones)
        // se aplican aqui mismo; el resto se entrega al NetEventHandler.
        void TickDispatch();

        // ULTIMO paso del frame: replica el estado (a NetUpdateFrequency Hz) y entrega al SendThread
        // todo lo que se haya encolado durante el frame.
        void TickFlush(float DeltaTime);

        // --- Envio (solo desde el hilo principal) -----------------------------------------
        // NO envian nada todavia: dejan el mensaje en una lista de pendientes que TickFlush
        // entrega al SendThread. Asi el hilo principal nunca toca un socket.
        void SendReliable(std::uint32_t ConnectionId, ByteBuffer Payload);   // TCP
        void SendUnreliable(std::uint32_t ConnectionId, ByteBuffer Payload); // UDP

        // Registro de actores replicados (el actor debe tener ya su NetId). Los punteros son
        // NO propietarios: quien crea el actor lo registra al crearlo y lo desregistra antes de
        // destruirlo (hoy: el GameMode).
        void RegisterReplicatedActor(Actor& InActor);
        void UnregisterReplicatedActor(std::uint32_t NetId);

    private:
        // ---------- Estado de una conexion TCP (una por cliente en el servidor) ----------
        struct Connection
        {
            std::uint32_t Id = 0;
            TcpSocket Tcp;
            ByteBuffer ReceiveBuffer;           // Bytes TCP recibidos que aun no forman un mensaje completo.
            IpEndpoint UdpEndpoint;             // Desde donde nos escribe por UDP (se aprende del primer paquete).
            bool bHasUdpEndpoint = false;
        };

        using ConnectionMap = std::unordered_map<std::uint32_t, std::unique_ptr<Connection>>;

        bool StartThreads();
        void PushIncomingEvent(NetEventType Type, std::uint32_t ConnectionId, bool bReliable, ByteBuffer Payload);

        // ---------- Codigo que se ejecuta en los HILOS DE RED ----------
        void ReceiveThreadMain(std::stop_token StopToken);
        void SendThreadMain(std::stop_token StopToken);
        void ReceiveUdpDatagram();
        void ReceiveTcpData(std::uint32_t ConnectionId);
        void DropConnection(std::uint32_t ConnectionId);
        void GatherTargets(std::uint32_t ConnectionId, std::vector<Connection*>& OutTargets); // El llamador debe tener ConnectionsMutex.
        void SendReliableNow(const OutgoingMessage& Message);
        void SendUnreliableNow(const OutgoingMessage& Message);
#ifdef SERVER
        void AcceptNewClient();
#endif
#ifdef CLIENT
        bool ConnectToServer();
#endif

        // ---------- Codigo que se ejecuta en el HILO PRINCIPAL ----------
        // true si el evento era de replicacion y ya se ha aplicado.
        bool TryHandleReplicationMessage(const NetEvent& Event);
#ifdef SERVER
        void ReplicateWorldState();                       // Servidor -> todos: posiciones de todos.
        void ApplyServerMove(std::uint32_t ConnectionId, NetReader& Reader);  // Cliente -> servidor: mi movimiento.
#endif
#ifdef CLIENT
        void ReplicateLocalMove();                        // Cliente -> servidor: mi posicion.
        void ApplyWorldState(NetReader& Reader);          // Servidor -> cliente: la de los demas.
#endif

        // ---------- Miembros ----------
        bool bRunning = false;
        bool bSocketSubsystemInitialized = false;
        NetEventHandler EventHandler;
#ifdef SERVER
        MoveValidator ServerMoveValidator; //[CAMBIO TANQUES] Si está vacío se acepta todo, como en el proyecto base.
#endif

        // Sockets. Los usan LOS DOS hilos de red a la vez (uno lee, otro escribe); Winsock lo permite.
        UdpSocket Udp;
#ifdef SERVER
        TcpSocket Listener; // Socket "de escucha": solo sirve para aceptar clientes nuevos.
#endif
#ifdef CLIENT
        IpEndpoint ServerEndpoint;                   // Se fija ANTES de crear los hilos: despues solo se lee.
        std::atomic<std::uint32_t> LocalPlayerId{ 0 };
        std::uint32_t MoveSequence = 0;              // Numero de ServerMove (para descartar los viejos).
#endif

        // Conexiones: las modifica el ReceiveThread, las lee el SendThread -> siempre bajo mutex.
        std::mutex ConnectionsMutex;
        ConnectionMap Connections;
        std::uint32_t NextConnectionId = FirstConnectionId; // Solo lo usa el ReceiveThread.

        // Las dos colas entre hilos.
        ConcurrentQueue<NetEvent> IncomingQueue;
        ConcurrentQueue<OutgoingMessage> OutgoingQueue;

        // Datos EXCLUSIVOS del hilo principal (sin mutex porque nadie mas los toca).
        std::vector<OutgoingMessage> PendingMessages;
        std::unordered_map<std::uint32_t, Actor*> ReplicatedActors;
        std::unordered_map<std::uint32_t, std::uint32_t> LastMoveSequence; // Servidor: ultimo ServerMove aplicado por jugador.
        float ReplicationTimer = 0.0f;

        // DECLARADOS LOS ULTIMOS a proposito: los miembros se destruyen en orden inverso, asi los
        // hilos se paran y se unen (join) PRIMERO, mientras colas y sockets que usan siguen vivos.
        // std::jthread (C++20) = std::thread que hace request_stop() + join() solo al destruirse.
        std::jthread ReceiveThread;
        std::jthread SendThread;
    };
}
