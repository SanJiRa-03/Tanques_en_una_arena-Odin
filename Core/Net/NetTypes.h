#pragma once

#include <cstdint> // uint8_t, uint32_t...: enteros de tamano EXACTO (los sockets necesitan saber cuantos bytes ocupan).
#include <vector>

namespace Engine
{
    // Un "paquete" de bytes crudos. uint8_t = 1 byte sin signo (0-255).
    using ByteBuffer = std::vector<std::uint8_t>;

    // Identificador de una conexion. Lo asigna el servidor (1, 2, 3...) cuando acepta un cliente y
    // coincide con el NetId del Character de ese jugador (asi un solo numero identifica al jugador,
    // a su conexion y a su personaje). En el cliente solo existe UNA conexion: la del servidor.
    inline constexpr std::uint32_t FirstConnectionId = 1;

    // Valor especial al ENVIAR: "a todas las conexiones" (broadcast). En el cliente, que solo
    // tiene al servidor, equivale a "al servidor".
    inline constexpr std::uint32_t AllConnections = 0;

    // Rol de red de un Actor (igual que ENetRole en Unreal). Responde a: "en ESTA maquina,
    // quien manda sobre este actor?".
    enum class NetRole : std::uint8_t
    {
        None,            // No participa en la red.
        SimulatedProxy,  // Copia de un actor ajeno: solo muestra lo que dice el servidor (interpola).
        AutonomousProxy, // Mi propio personaje en MI cliente: lo muevo yo y aviso al servidor.
        Authority        // El servidor: su version del actor es la "verdadera".
    };

    // Canal de envio. Reliable = TCP (llega siempre y en orden). Unreliable = UDP (rapido pero
    // puede perderse o llegar desordenado).
    enum class NetChannel : std::uint8_t
    {
        Reliable,
        Unreliable
    };

    // Lo que los hilos de red le cuentan al hilo principal (a traves de la cola concurrente).
    enum class NetEventType : std::uint8_t
    {
        Connected,        // Servidor: un cliente se ha conectado. Cliente: ya estoy conectado al servidor.
        ConnectionFailed, // Cliente: no se pudo conectar al servidor.
        Disconnected,     // Servidor: un cliente se ha ido. Cliente: se perdio la conexion con el servidor.
        MessageReceived   // Ha llegado un mensaje (ver Payload y bReliable).
    };

    // Un "evento de red" ya listo para que el hilo principal lo procese. Struct simple (agregado):
    // solo agrupa datos. Se COPIA/MUEVE a traves de la cola, por eso no guarda punteros a nada.
    struct NetEvent
    {
        NetEventType Type = NetEventType::MessageReceived;
        std::uint32_t ConnectionId = 0;
        bool bReliable = false; // true si llego por TCP, false si llego por UDP.
        ByteBuffer Payload;     // Primer byte = NetMessageType (ver NetProtocol.h).
    };

    // Un mensaje que el hilo principal quiere enviar. Lo recoge el hilo de envio.
    struct OutgoingMessage
    {
        NetChannel Channel = NetChannel::Reliable;
        std::uint32_t ConnectionId = AllConnections;
        ByteBuffer Payload;
    };
}
