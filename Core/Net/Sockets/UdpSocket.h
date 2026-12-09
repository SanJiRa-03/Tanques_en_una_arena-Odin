#pragma once

#include "Core/Net/Sockets/SocketTypes.h"

namespace Engine
{
    // Socket UDP: envia "datagramas" sueltos. Sin conexion, sin garantias:
    //   - un datagrama puede perderse, duplicarse o llegar desordenado;
    //   - pero cada uno llega ENTERO (se conservan las fronteras) y el envio es muy barato.
    // Ideal para datos que se repiten constantemente (posiciones), donde el ultimo paquete
    // sustituye a los anteriores. Un unico socket UDP sirve para hablar con TODOS los clientes.
    //
    // Clase "propietaria de un recurso del SO" (el socket): copia PROHIBIDA, movimiento PERMITIDO.
    // Contrasta con Actor (ni copia ni mueve) y con Vector2 (se copia libremente): un socket no
    // se puede duplicar (dos objetos cerrarian el mismo socket), pero si cederse a otro objeto.
    class UdpSocket
    {
    public:
        UdpSocket() = default;
        ~UdpSocket(); // Cierra el socket (RAII).

        UdpSocket(const UdpSocket&) = delete;
        UdpSocket& operator=(const UdpSocket&) = delete;

        // "noexcept": promete no lanzar excepciones; los contenedores estandar (std::vector...)
        // solo MUEVEN en vez de copiar si el movimiento es noexcept.
        UdpSocket(UdpSocket&& Other) noexcept;
        UdpSocket& operator=(UdpSocket&& Other) noexcept;

        // Crea el socket y lo asocia a un puerto local (LocalPort 0 = que el SO elija uno libre).
        // El servidor necesita un puerto conocido; el cliente le basta con uno cualquiera.
        bool Open(std::uint16_t LocalPort);
        void Close();

        bool IsOpen() const;
        SocketHandle GetHandle() const;

        // Envia un datagrama. Devuelve los bytes enviados o -1 si hubo error.
        int SendTo(const std::uint8_t* Data, int Size, const IpEndpoint& Destination);

        // Recibe un datagrama (BLOQUEA si no hay; llamar solo cuando WaitReadable dijo que hay).
        // Devuelve los bytes recibidos o -1 si hubo error. OutSender = quien lo envio.
        int ReceiveFrom(std::uint8_t* Buffer, int Capacity, IpEndpoint& OutSender);

    private:
        SocketHandle Handle = InvalidSocketHandle;
    };
}
