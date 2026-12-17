#include "Core/Net/NetDriver.h"
#include "Core/Actor.h"
#include "Core/Net/NetBuffer.h"
#include "Core/Net/NetProtocol.h"
#include "Core/Net/Sockets/SocketSubsystem.h"

#include <chrono>
#include <cmath>   // std::isfinite
#include <cstdio>  // std::printf
#include <utility>

namespace Engine
{
    NetDriver::NetDriver() = default;

    NetDriver::~NetDriver()
    {
        Shutdown();
    }

    // =========================================================================================
    //  Arranque y parada (hilo principal)
    // =========================================================================================

#ifdef SERVER
    bool NetDriver::InitAsServer(std::uint16_t Port)
    {
        if (bRunning)
        {
            return false;
        }

        if (!SocketSubsystem::Initialize())
        {
            return false;
        }
        bSocketSubsystemInitialized = true;

        // El servidor usa el MISMO numero de puerto para TCP y UDP (son espacios de puertos distintos).
        if (!Udp.Open(Port) || !Listener.Listen(Port))
        {
            std::printf("[Net] No se pudo abrir el puerto %u (error %d). Hay otro servidor en marcha?\n",
                static_cast<unsigned>(Port), SocketSubsystem::GetLastErrorCode());
            Shutdown();
            return false;
        }

        StartThreads();
        bRunning = true;
        std::printf("[Net] Servidor escuchando en el puerto %u (TCP y UDP)\n", static_cast<unsigned>(Port));
        return true;
    }
#endif

#ifdef CLIENT
    bool NetDriver::InitAsClient(const std::string& ServerHost, std::uint16_t ServerPort)
    {
        if (bRunning)
        {
            return false;
        }

        if (!SocketSubsystem::Initialize())
        {
            return false;
        }
        bSocketSubsystemInitialized = true;

        if (!IpEndpoint::TryResolve(ServerHost, ServerPort, ServerEndpoint))
        {
            std::printf("[Net] No se pudo resolver '%s'\n", ServerHost.c_str());
            Shutdown();
            return false;
        }

        // Puerto local 0: que el SO elija uno libre (asi pueden coexistir varios clientes en un PC).
        if (!Udp.Open(0))
        {
            Shutdown();
            return false;
        }

        // La conexion TCP la hace el ReceiveThread: connect puede tardar y el juego no debe esperar.
        StartThreads();
        bRunning = true;
        std::printf("[Net] Cliente: conectando con %s ...\n", ServerEndpoint.ToString().c_str());
        return true;
    }

    void NetDriver::SetLocalPlayerId(std::uint32_t PlayerId)
    {
        LocalPlayerId.store(PlayerId);
    }

    std::uint32_t NetDriver::GetLocalPlayerId() const
    {
        return LocalPlayerId.load();
    }
#endif

    bool NetDriver::StartThreads()
    {
        // Lambda que captura "this" para poder llamar a metodos del NetDriver desde el nuevo hilo.
        // std::jthread le pasa automaticamente un stop_token (la "senal de parar") si la funcion lo pide.
        ReceiveThread = std::jthread([this](std::stop_token StopToken) { ReceiveThreadMain(StopToken); });
        SendThread = std::jthread([this](std::stop_token StopToken) { SendThreadMain(StopToken); });
        return true;
    }

    void NetDriver::Shutdown()
    {
        // 1) Pedimos a los hilos que paren y esperamos a que terminen (join). request_stop tambien
        //    despierta al SendThread si estaba dormido esperando mensajes.
        if (ReceiveThread.joinable())
        {
            ReceiveThread.request_stop();
            ReceiveThread.join();
        }
        if (SendThread.joinable())
        {
            SendThread.request_stop();
            SendThread.join();
        }

        // 2) Con los hilos parados ya nadie mas toca esto: se puede limpiar sin mutex.
        Connections.clear(); // Cada Connection cierra su socket TCP al destruirse (RAII).
        Udp.Close();
#ifdef SERVER
        Listener.Close();
#endif
        PendingMessages.clear();
        ReplicatedActors.clear();
        LastMoveSequence.clear();

        if (bSocketSubsystemInitialized)
        {
            SocketSubsystem::Shutdown();
            bSocketSubsystemInitialized = false;
        }

        bRunning = false;
    }

    bool NetDriver::IsRunning() const
    {
        return bRunning;
    }

    void NetDriver::SetEventHandler(NetEventHandler InHandler)
    {
        EventHandler = std::move(InHandler);
    }

#ifdef SERVER
    //[CAMBIO TANQUES] Guardo el validador con std::move, igual que SetEventHandler guarda el EventHandler.
    void NetDriver::SetMoveValidator(MoveValidator InValidator)
    {
        ServerMoveValidator = std::move(InValidator);
    }
#endif

    // =========================================================================================
    //  HILO PRINCIPAL: los dos extremos del frame de red
    // =========================================================================================

    void NetDriver::TickDispatch()
    {
        if (!bRunning)
        {
            return;
        }

        // TryPop NUNCA espera: si no hay nada, seguimos con el frame.
        NetEvent Event;
        while (IncomingQueue.TryPop(Event))
        {
            // Posiciones (replicacion): las aplica el propio NetDriver. Lo demas, al GameMode.
            if (TryHandleReplicationMessage(Event))
            {
                continue;
            }

            if (EventHandler)
            {
                EventHandler(Event);
            }
        }
    }

    void NetDriver::TickFlush(float DeltaTime)
    {
        if (!bRunning)
        {
            return;
        }

        // No replicamos cada frame (60/s) sino a NetUpdateFrequency (30/s): con acumulador de tiempo.
        ReplicationTimer += DeltaTime;
        const float ReplicationInterval = 1.0f / NetUpdateFrequency;
        if (ReplicationTimer >= ReplicationInterval)
        {
            ReplicationTimer -= ReplicationInterval;
            if (ReplicationTimer >= ReplicationInterval)
            {
                ReplicationTimer = 0.0f; // Frame muy lento: no intentamos "recuperar" paquetes atrasados.
            }

#ifdef SERVER
            ReplicateWorldState();
#endif
#ifdef CLIENT
            ReplicateLocalMove();
#endif
        }

        // Paso final: entregamos al SendThread todo lo acumulado en este frame. A partir de aqui
        // los hilos de red se encargan; el hilo principal sigue con el siguiente frame.
        for (OutgoingMessage& Message : PendingMessages)
        {
            OutgoingQueue.Push(std::move(Message));
        }
        PendingMessages.clear();
    }

    void NetDriver::SendReliable(std::uint32_t ConnectionId, ByteBuffer Payload)
    {
        if (!bRunning)
        {
            return;
        }

        PendingMessages.push_back(OutgoingMessage{ NetChannel::Reliable, ConnectionId, std::move(Payload) });
    }

    void NetDriver::SendUnreliable(std::uint32_t ConnectionId, ByteBuffer Payload)
    {
        if (!bRunning)
        {
            return;
        }

        PendingMessages.push_back(OutgoingMessage{ NetChannel::Unreliable, ConnectionId, std::move(Payload) });
    }

    void NetDriver::RegisterReplicatedActor(Actor& InActor)
    {
        ReplicatedActors[InActor.GetNetId()] = &InActor;
    }

    void NetDriver::UnregisterReplicatedActor(std::uint32_t NetId)
    {
        ReplicatedActors.erase(NetId);
        LastMoveSequence.erase(NetId);
    }

    // =========================================================================================
    //  Replicacion (hilo principal)
    // =========================================================================================

    bool NetDriver::TryHandleReplicationMessage(const NetEvent& Event)
    {
        // La replicacion de posiciones viaja por UDP.
        if (Event.Type != NetEventType::MessageReceived || Event.bReliable)
        {
            return false;
        }

        NetReader Reader(Event.Payload);
        std::uint8_t MessageType = 0;
        if (!Reader.ReadU8(MessageType))
        {
            return true; // Mensaje vacio: lo descartamos.
        }

#ifdef SERVER
        if (MessageType == static_cast<std::uint8_t>(NetMessageType::ServerMove))
        {
            ApplyServerMove(Event.ConnectionId, Reader);
            return true;
        }
#endif
#ifdef CLIENT
        if (MessageType == static_cast<std::uint8_t>(NetMessageType::WorldState))
        {
            ApplyWorldState(Reader);
            return true;
        }
#endif

        return false;
    }

#ifdef SERVER
    // Servidor -> clientes: "estas son las posiciones de TODOS los actores" (un solo datagrama).
    // Cada cliente aplica solo lo que le interesa.
    void NetDriver::ReplicateWorldState()
    {
        if (ReplicatedActors.empty())
        {
            return;
        }

        // Cada entrada ocupa 12 bytes; limitamos para no superar MaxUdpPacketSize.
        const std::size_t MaxEntries = (MaxUdpPacketSize - 8) / 12;

        NetWriter Writer;
        Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::WorldState));
        Writer.WriteU16(static_cast<std::uint16_t>(ReplicatedActors.size() < MaxEntries ? ReplicatedActors.size() : MaxEntries));

        std::size_t Written = 0;
        for (const std::pair<const std::uint32_t, Actor*>& Entry : ReplicatedActors)
        {
            if (Written == MaxEntries)
            {
                break;
            }

            const Vector2& Position = Entry.second->GetTransform().GetPosition();
            Writer.WriteU32(Entry.first);
            Writer.WriteFloat(Position.X);
            Writer.WriteFloat(Position.Y);
            ++Written;
        }

        SendUnreliable(AllConnections, Writer.Take());
    }

    // Un cliente nos dice donde esta SU personaje (en Unreal: la RPC "ServerMove" del CharacterMovement).
    void NetDriver::ApplyServerMove(std::uint32_t ConnectionId, NetReader& Reader)
    {
        std::uint32_t Sequence = 0;
        float X = 0.0f;
        float Y = 0.0f;
        if (!Reader.ReadU32(Sequence) || !Reader.ReadFloat(X) || !Reader.ReadFloat(Y))
        {
            return; // Paquete truncado.
        }

        // Nunca nos fiamos de lo que llega: un NaN en una posicion estropearia todo el mundo.
        // Un servidor "de verdad" tambien validaria aqui la velocidad y las colisiones
        // (el servidor es la AUTORIDAD: puede rechazar o corregir al cliente).
        if (!std::isfinite(X) || !std::isfinite(Y))
        {
            return;
        }

        // El jugador es el dueno de la CONEXION por la que llego el paquete (ConnectionId == NetId
        // de su personaje). No usamos ningun id escrito dentro del paquete: asi un cliente no puede
        // mover el personaje de otro.
        std::unordered_map<std::uint32_t, Actor*>::iterator Found = ReplicatedActors.find(ConnectionId);
        if (Found == ReplicatedActors.end())
        {
            return;
        }

        // UDP puede entregar paquetes desordenados: si llega uno mas viejo que el ultimo aplicado, se ignora.
        std::uint32_t& LastSequence = LastMoveSequence[ConnectionId];
        if (Sequence <= LastSequence)
        {
            return;
        }
        LastSequence = Sequence;

        //[CAMBIO TANQUES] El servidor manda: antes de aplicar la posición se la paso al validador (el GameMode), que la puede rechazar o corregir.
        //Primero miro que haya validador (un std::function vacío se puede comprobar como un bool).
        Vector2 Accepted{ X, Y };
        if (ServerMoveValidator && !ServerMoveValidator(ConnectionId, Vector2{ X, Y }, Accepted))
        {
            return;
        }

        Found->second->GetTransform().SetPosition(Accepted);
    }
#endif

#ifdef CLIENT
    // Cliente -> servidor: "mi personaje esta aqui". Es una PREDICCION simplificada: el cliente
    // mueve su personaje al instante (sin esperar al servidor, para que el control se sienta bien)
    // y le informa de ello.
    void NetDriver::ReplicateLocalMove()
    {
        const std::uint32_t PlayerId = LocalPlayerId.load();
        if (PlayerId == 0)
        {
            return; // Aun no sabemos quienes somos (falta el Welcome).
        }

        std::unordered_map<std::uint32_t, Actor*>::iterator Found = ReplicatedActors.find(PlayerId);
        if (Found == ReplicatedActors.end() || Found->second->GetNetRole() != NetRole::AutonomousProxy)
        {
            return;
        }

        const Vector2& Position = Found->second->GetTransform().GetPosition();

        NetWriter Writer;
        Writer.WriteU8(static_cast<std::uint8_t>(NetMessageType::ServerMove));
        Writer.WriteU32(++MoveSequence);
        Writer.WriteFloat(Position.X);
        Writer.WriteFloat(Position.Y);
        SendUnreliable(AllConnections, Writer.Take());
    }

    // Servidor -> cliente: posiciones oficiales de todos. Solo actualiza a los SimulatedProxy
    // (los de los demas jugadores). Nuestro propio personaje lo controlamos nosotros.
    void NetDriver::ApplyWorldState(NetReader& Reader)
    {
        std::uint16_t Count = 0;
        if (!Reader.ReadU16(Count))
        {
            return;
        }

        for (std::uint16_t Index = 0; Index < Count; ++Index)
        {
            std::uint32_t NetId = 0;
            float X = 0.0f;
            float Y = 0.0f;
            if (!Reader.ReadU32(NetId) || !Reader.ReadFloat(X) || !Reader.ReadFloat(Y))
            {
                return;
            }

            if (!std::isfinite(X) || !std::isfinite(Y))
            {
                continue;
            }

            // Puede que el actor aun no exista (su SpawnActor va por TCP y puede llegar despues).
            std::unordered_map<std::uint32_t, Actor*>::iterator Found = ReplicatedActors.find(NetId);
            if (Found != ReplicatedActors.end() && Found->second->GetNetRole() == NetRole::SimulatedProxy)
            {
                Found->second->SetReplicatedPosition({ X, Y });
            }
        }
    }
#endif

    // =========================================================================================
    //  HILO DE RECEPCION (ReceiveThread). Aqui NO se toca ningun Actor.
    // =========================================================================================

    void NetDriver::PushIncomingEvent(NetEventType Type, std::uint32_t ConnectionId, bool bReliable, ByteBuffer Payload)
    {
        NetEvent Event;
        Event.Type = Type;
        Event.ConnectionId = ConnectionId;
        Event.bReliable = bReliable;
        Event.Payload = std::move(Payload);
        IncomingQueue.Push(std::move(Event));
    }

    void NetDriver::ReceiveThreadMain(std::stop_token StopToken)
    {
#ifdef CLIENT
        if (!ConnectToServer())
        {
            std::printf("[Net] No se pudo conectar con el servidor %s\n", ServerEndpoint.ToString().c_str());
            PushIncomingEvent(NetEventType::ConnectionFailed, FirstConnectionId, true, ByteBuffer());
            return; // Este hilo termina; Shutdown() hara join sobre un hilo ya acabado, sin problema.
        }
#endif

        std::vector<SocketHandle> Handles;
        std::vector<std::uint32_t> ConnectionIds; // En paralelo a Handles (desde FirstConnectionIndex).
        std::vector<bool> Readable;

        while (!StopToken.stop_requested())
        {
            // Reconstruimos la lista de sockets a vigilar: [0]=UDP, [1]=escucha (solo servidor), luego un TCP por conexion.
            Handles.clear();
            ConnectionIds.clear();
            Handles.push_back(Udp.GetHandle());
#ifdef SERVER
            Handles.push_back(Listener.GetHandle());
#endif
            const std::size_t FirstConnectionIndex = Handles.size();

            {
                std::lock_guard<std::mutex> Lock(ConnectionsMutex);
                for (const ConnectionMap::value_type& Entry : Connections)
                {
                    Handles.push_back(Entry.second->Tcp.GetHandle());
                    ConnectionIds.push_back(Entry.first);
                }
            }

            // Dormimos hasta 50 ms o hasta que algun socket tenga algo. El timeout permite
            // comprobar StopToken con regularidad para poder cerrar.
            if (!SocketSubsystem::WaitReadable(Handles, 50, Readable))
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }

            if (Readable[0])
            {
                ReceiveUdpDatagram();
            }
#ifdef SERVER
            if (Readable[1])
            {
                AcceptNewClient();
            }
#endif
            for (std::size_t Index = FirstConnectionIndex; Index < Handles.size(); ++Index)
            {
                if (Readable[Index])
                {
                    ReceiveTcpData(ConnectionIds[Index - FirstConnectionIndex]);
                }
            }
        }
    }

#ifdef SERVER
    void NetDriver::AcceptNewClient()
    {
        IpEndpoint Remote;
        TcpSocket ClientSocket = Listener.Accept(Remote);
        if (!ClientSocket.IsOpen())
        {
            return;
        }

        std::unique_ptr<Connection> NewConnection = std::make_unique<Connection>();
        NewConnection->Id = NextConnectionId++;
        NewConnection->Tcp = std::move(ClientSocket); // Movimiento: el socket pasa a vivir dentro de la Connection.
        const std::uint32_t NewId = NewConnection->Id;

        {
            std::lock_guard<std::mutex> Lock(ConnectionsMutex);
            Connections[NewId] = std::move(NewConnection);
        }

        std::printf("[Net] Cliente %u conectado desde %s\n", static_cast<unsigned>(NewId), Remote.ToString().c_str());
        PushIncomingEvent(NetEventType::Connected, NewId, true, ByteBuffer());
    }
#endif

#ifdef CLIENT
    bool NetDriver::ConnectToServer()
    {
        std::unique_ptr<Connection> NewConnection = std::make_unique<Connection>();
        NewConnection->Id = FirstConnectionId;

        if (!NewConnection->Tcp.Connect(ServerEndpoint, 3000))
        {
            return false;
        }

        {
            std::lock_guard<std::mutex> Lock(ConnectionsMutex);
            Connections[FirstConnectionId] = std::move(NewConnection);
        }

        PushIncomingEvent(NetEventType::Connected, FirstConnectionId, true, ByteBuffer());
        return true;
    }
#endif

    void NetDriver::ReceiveUdpDatagram()
    {
        static constexpr int BufferSize = 2048;
        std::uint8_t Datagram[BufferSize];
        IpEndpoint Sender;

        const int Received = Udp.ReceiveFrom(Datagram, BufferSize, Sender);

        // Cabecera = 4 bytes (SenderId) + al menos 1 byte de mensaje.
        if (Received < 5)
        {
            return;
        }

        const std::uint32_t SenderId = static_cast<std::uint32_t>(Datagram[0])
            | (static_cast<std::uint32_t>(Datagram[1]) << 8)
            | (static_cast<std::uint32_t>(Datagram[2]) << 16)
            | (static_cast<std::uint32_t>(Datagram[3]) << 24);

        ByteBuffer Payload(Datagram + 4, Datagram + Received);

#ifdef SERVER
        {
            std::lock_guard<std::mutex> Lock(ConnectionsMutex);
            ConnectionMap::iterator Found = Connections.find(SenderId);
            if (Found == Connections.end())
            {
                return; // Id desconocido: ignoramos el paquete.
            }

            // Asi aprende el servidor a donde contestar por UDP: la direccion desde la que le escribe cada cliente.
            // (Un servidor real validaria esto con un token secreto; aqui basta con el id.)
            Found->second->UdpEndpoint = Sender;
            Found->second->bHasUdpEndpoint = true;
        }

        PushIncomingEvent(NetEventType::MessageReceived, SenderId, false, std::move(Payload));
#endif
#ifdef CLIENT
        // Solo aceptamos datagramas que vengan del servidor.
        if (!(Sender == ServerEndpoint))
        {
            return;
        }

        PushIncomingEvent(NetEventType::MessageReceived, FirstConnectionId, false, std::move(Payload));
#endif
    }

    void NetDriver::ReceiveTcpData(std::uint32_t ConnectionId)
    {
        Connection* Conn = nullptr;
        {
            std::lock_guard<std::mutex> Lock(ConnectionsMutex);
            ConnectionMap::iterator Found = Connections.find(ConnectionId);
            if (Found == Connections.end())
            {
                return;
            }
            Conn = Found->second.get();
        }
        // Conn sigue siendo valido sin mutex: SOLO este hilo borra conexiones.

        std::uint8_t Chunk[4096];
        const int Received = Conn->Tcp.Receive(Chunk, sizeof(Chunk));
        if (Received <= 0)
        {
            DropConnection(ConnectionId); // 0 = cierre limpio, <0 = error: en ambos casos, adios.
            return;
        }

        ByteBuffer& Buffer = Conn->ReceiveBuffer;
        Buffer.insert(Buffer.end(), Chunk, Chunk + Received);

        // TCP no respeta fronteras: aqui puede haber medio mensaje, uno, o varios pegados.
        // Sacamos todos los mensajes COMPLETOS ([Length:u16][Payload]) y dejamos el resto para la proxima lectura.
        std::size_t Offset = 0;
        while (Buffer.size() - Offset >= 2)
        {
            const std::size_t Length = static_cast<std::size_t>(Buffer[Offset]) | (static_cast<std::size_t>(Buffer[Offset + 1]) << 8);
            if (Length == 0 || Length > MaxTcpPayloadSize)
            {
                std::printf("[Net] Mensaje TCP invalido de la conexion %u: se cierra\n", static_cast<unsigned>(ConnectionId));
                DropConnection(ConnectionId);
                return;
            }

            if (Buffer.size() - Offset < 2 + Length)
            {
                break; // Mensaje incompleto: esperamos a que lleguen mas bytes.
            }

            ByteBuffer Payload(Buffer.begin() + Offset + 2, Buffer.begin() + Offset + 2 + Length);
            PushIncomingEvent(NetEventType::MessageReceived, ConnectionId, true, std::move(Payload));
            Offset += 2 + Length;
        }

        Buffer.erase(Buffer.begin(), Buffer.begin() + Offset);
    }

    void NetDriver::DropConnection(std::uint32_t ConnectionId)
    {
        {
            std::lock_guard<std::mutex> Lock(ConnectionsMutex);
            Connections.erase(ConnectionId); // Destruir la Connection cierra su socket.
        }

        std::printf("[Net] Conexion %u cerrada\n", static_cast<unsigned>(ConnectionId));
        PushIncomingEvent(NetEventType::Disconnected, ConnectionId, true, ByteBuffer());
    }

    // =========================================================================================
    //  HILO DE ENVIO (SendThread). Aqui NO se toca ningun Actor.
    // =========================================================================================

    void NetDriver::SendThreadMain(std::stop_token StopToken)
    {
        OutgoingMessage Message;

        // WaitPop duerme hasta que el hilo principal (TickFlush) deje mensajes, o hasta que se pida parar.
        while (OutgoingQueue.WaitPop(Message, StopToken))
        {
            if (Message.Channel == NetChannel::Reliable)
            {
                SendReliableNow(Message);
            }
            else
            {
                SendUnreliableNow(Message);
            }
        }
    }

    void NetDriver::GatherTargets(std::uint32_t ConnectionId, std::vector<Connection*>& OutTargets)
    {
        if (ConnectionId == AllConnections)
        {
            for (ConnectionMap::value_type& Entry : Connections)
            {
                OutTargets.push_back(Entry.second.get());
            }
        }
        else
        {
            ConnectionMap::iterator Found = Connections.find(ConnectionId);
            if (Found != Connections.end())
            {
                OutTargets.push_back(Found->second.get());
            }
        }
    }

    void NetDriver::SendReliableNow(const OutgoingMessage& Message)
    {
        if (Message.Payload.empty() || Message.Payload.size() > MaxTcpPayloadSize)
        {
            std::printf("[Net] Mensaje TCP descartado (tamano %zu)\n", Message.Payload.size());
            return;
        }

        // Marco TCP: [Length:u16][Payload].
        ByteBuffer Frame;
        Frame.reserve(2 + Message.Payload.size());
        Frame.push_back(static_cast<std::uint8_t>(Message.Payload.size() & 0xFF));
        Frame.push_back(static_cast<std::uint8_t>(Message.Payload.size() >> 8));
        Frame.insert(Frame.end(), Message.Payload.begin(), Message.Payload.end());

        // Mantenemos el mutex mientras enviamos: asi el ReceiveThread no puede destruir una
        // conexion justo cuando la estamos usando. Los mensajes son diminutos; el bloqueo es breve.
        std::lock_guard<std::mutex> Lock(ConnectionsMutex);
        std::vector<Connection*> Targets;
        GatherTargets(Message.ConnectionId, Targets);

        for (Connection* Target : Targets)
        {
            if (!Target->Tcp.SendAll(Frame.data(), static_cast<int>(Frame.size())))
            {
                // No la cerramos aqui: el ReceiveThread notara el cierre y llevara el control de la conexion.
                std::printf("[Net] Fallo al enviar por TCP a la conexion %u\n", static_cast<unsigned>(Target->Id));
            }
        }
    }

    void NetDriver::SendUnreliableNow(const OutgoingMessage& Message)
    {
        if (Message.Payload.empty() || Message.Payload.size() + 4 > MaxUdpPacketSize)
        {
            std::printf("[Net] Datagrama UDP descartado (tamano %zu)\n", Message.Payload.size());
            return;
        }

        // Datagrama: [SenderId:u32][Payload]. Servidor: id 0. Cliente: su PlayerId.
        std::uint32_t SenderId = 0;
#ifdef CLIENT
        SenderId = LocalPlayerId.load();
#endif

        ByteBuffer Datagram;
        Datagram.reserve(4 + Message.Payload.size());
        Datagram.push_back(static_cast<std::uint8_t>(SenderId & 0xFF));
        Datagram.push_back(static_cast<std::uint8_t>((SenderId >> 8) & 0xFF));
        Datagram.push_back(static_cast<std::uint8_t>((SenderId >> 16) & 0xFF));
        Datagram.push_back(static_cast<std::uint8_t>((SenderId >> 24) & 0xFF));
        Datagram.insert(Datagram.end(), Message.Payload.begin(), Message.Payload.end());

#ifdef SERVER
        std::lock_guard<std::mutex> Lock(ConnectionsMutex);
        std::vector<Connection*> Targets;
        GatherTargets(Message.ConnectionId, Targets);

        for (Connection* Target : Targets)
        {
            // Aun no sabemos a donde contestar a quien no nos ha escrito nunca por UDP.
            if (Target->bHasUdpEndpoint)
            {
                Udp.SendTo(Datagram.data(), static_cast<int>(Datagram.size()), Target->UdpEndpoint);
            }
        }
#endif
#ifdef CLIENT
        // El cliente solo habla con el servidor.
        Udp.SendTo(Datagram.data(), static_cast<int>(Datagram.size()), ServerEndpoint);
#endif
    }
}
