#include "Core/Net/Sockets/UdpSocket.h"
#include "Core/Net/Sockets/SocketInternal.h"

#include <utility> // std::exchange

// Esta constante de Windows no esta en los headers habituales; se define a mano si falta.
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

namespace Engine
{
    UdpSocket::~UdpSocket()
    {
        Close();
    }

    // std::exchange(A, B): devuelve el valor antiguo de A y le asigna B. Aqui: "me quedo con el
    // socket del otro y dejo al otro sin socket" (asi solo UN objeto lo cerrara).
    UdpSocket::UdpSocket(UdpSocket&& Other) noexcept
        : Handle(std::exchange(Other.Handle, InvalidSocketHandle))
    {
    }

    UdpSocket& UdpSocket::operator=(UdpSocket&& Other) noexcept
    {
        if (this != &Other) // Protege contra "x = std::move(x)".
        {
            Close(); // Primero cerramos el socket que ya tuvieramos.
            Handle = std::exchange(Other.Handle, InvalidSocketHandle);
        }

        return *this;
    }

    bool UdpSocket::Open(std::uint16_t LocalPort)
    {
        Close();

        const SOCKET NewSocket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (NewSocket == INVALID_SOCKET)
        {
            return false;
        }

        // Peculiaridad de Windows: si enviamos un datagrama a un puerto donde nadie escucha, el SO
        // recibe un aviso ICMP y hace que el SIGUIENTE recvfrom falle con WSAECONNRESET, aunque no
        // tenga nada que ver. Con esto se desactiva ese comportamiento.
        //
        // Que es "WSA"? Son las siglas de Windows Sockets API (Winsock), la libreria de sockets de
        // Windows. Se basa en la API clasica de sockets de UNIX/BSD (socket, bind, send, recv...,
        // que llevan el nombre "normal") y le anade funciones y constantes propias de Windows, que
        // llevan el prefijo WSA: WSAStartup, WSAIoctl, WSAPoll, WSAGetLastError, WSAEWOULDBLOCK...
        // Asi, a simple vista: sin prefijo = API clasica, con WSA = extension de Windows.
        //
        // WSAIoctl cambia una opcion interna de ESTE socket (solo de este; no afecta a los demas
        // sockets ni a otros programas) y se pierde cuando se cierra con closesocket. Es parecido a setsockopt.
        //
        // BOOL y DWORD no son tipos "especiales": son nombres que Windows da a un int (BOOL) y a un
        // entero sin signo de 32 bits (DWORD). Se usan porque asi esta escrita la firma de WSAIoctl.
        // BytesReturned es un parametro de SALIDA que la funcion exige rellenar; aqui no lo usamos.
        BOOL bNewBehavior = FALSE;
        DWORD BytesReturned = 0;
        WSAIoctl(NewSocket, SIO_UDP_CONNRESET, &bNewBehavior, sizeof(bNewBehavior), nullptr, 0, &BytesReturned, nullptr, nullptr);

        // INADDR_ANY = escuchar en todas las interfaces de red del equipo.
        sockaddr_in Local{};
        Local.sin_family = AF_INET;
        Local.sin_addr.s_addr = htonl(INADDR_ANY);
        Local.sin_port = htons(LocalPort);

        // "::bind" (con ::) = la funcion global de Winsock, no ningun metodo de esta clase.
        if (::bind(NewSocket, reinterpret_cast<const sockaddr*>(&Local), sizeof(Local)) == SOCKET_ERROR)
        {
            ::closesocket(NewSocket);
            return false;
        }

        Handle = static_cast<SocketHandle>(NewSocket);
        return true;
    }

    void UdpSocket::Close()
    {
        if (Handle != InvalidSocketHandle)
        {
            ::closesocket(static_cast<SOCKET>(Handle));
            Handle = InvalidSocketHandle;
        }
    }

    bool UdpSocket::IsOpen() const
    {
        return Handle != InvalidSocketHandle;
    }

    SocketHandle UdpSocket::GetHandle() const
    {
        return Handle;
    }

    int UdpSocket::SendTo(const std::uint8_t* Data, int Size, const IpEndpoint& Destination)
    {
        const sockaddr_in Address = ToSockAddr(Destination);
        return ::sendto(static_cast<SOCKET>(Handle), reinterpret_cast<const char*>(Data), Size, 0,
            reinterpret_cast<const sockaddr*>(&Address), sizeof(Address));
    }

    int UdpSocket::ReceiveFrom(std::uint8_t* Buffer, int Capacity, IpEndpoint& OutSender)
    {
        sockaddr_in From{};
        int FromLength = sizeof(From);

        const int Received = ::recvfrom(static_cast<SOCKET>(Handle), reinterpret_cast<char*>(Buffer), Capacity, 0,
            reinterpret_cast<sockaddr*>(&From), &FromLength);

        if (Received >= 0)
        {
            OutSender = FromSockAddr(From);
        }

        return Received;
    }
}
