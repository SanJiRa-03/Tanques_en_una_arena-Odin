#pragma once

#include "Core/Net/Sockets/SocketTypes.h"

namespace Engine
{
    // Socket TCP: una CONEXION entre dos extremos. Garantiza que los bytes llegan todos, sin
    // duplicados y EN ORDEN (si se pierde algo, el sistema lo reenvia solo). A cambio es mas
    // lento y, ojo, es un FLUJO de bytes: no conserva las fronteras entre envios (por eso el
    // protocolo antepone la longitud a cada mensaje, ver NetProtocol.h).
    //
    // Un mismo tipo sirve para los tres papeles:
    //   - cliente:   Connect() hacia el servidor
    //   - servidor:  Listen() y luego Accept() por cada cliente (Accept devuelve un TcpSocket
    //                NUEVO para hablar con ese cliente concreto)
    // Al igual que UdpSocket: copia prohibida, movimiento permitido (ver el comentario alli).
    class TcpSocket
    {
    public:
        TcpSocket() = default;
        ~TcpSocket();

        TcpSocket(const TcpSocket&) = delete;
        TcpSocket& operator=(const TcpSocket&) = delete;
        TcpSocket(TcpSocket&& Other) noexcept;
        TcpSocket& operator=(TcpSocket&& Other) noexcept;

        // Cliente: conecta con el servidor. Espera como maximo TimeoutMs milisegundos.
        bool Connect(const IpEndpoint& Remote, int TimeoutMs);

        // Servidor: queda a la escucha en un puerto. Backlog = cuantas conexiones pueden esperar en cola.
        bool Listen(std::uint16_t Port, int Backlog = 8);

        // Servidor: acepta una conexion pendiente (llamar cuando WaitReadable avise de que hay una).
        // Devuelve el socket de ese cliente (no abierto si fallo). Se devuelve POR VALOR: como
        // la clase se puede mover, no se copia nada.
        TcpSocket Accept(IpEndpoint& OutRemote);

        void Close();
        bool IsOpen() const;
        SocketHandle GetHandle() const;

        // Envia TODOS los bytes (send puede enviar solo una parte, asi que repite hasta acabar).
        bool SendAll(const std::uint8_t* Data, int Size);

        // Recibe lo que haya disponible (hasta Capacity bytes). Devuelve:
        //   > 0  bytes recibidos
        //   = 0  el otro extremo cerro la conexion limpiamente
        //   < 0  error
        int Receive(std::uint8_t* Buffer, int Capacity);

    private:
        // Desactiva el algoritmo de Nagle: por defecto TCP espera un poco para juntar mensajes
        // pequenos en un paquete (ahorra ancho de banda pero anade latencia). En un juego queremos
        // que cada mensaje salga ya.
        void SetNoDelay();

        SocketHandle Handle = InvalidSocketHandle;
    };
}
