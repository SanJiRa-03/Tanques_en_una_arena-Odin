#include "Core/Net/Sockets/TcpSocket.h"
#include "Core/Net/Sockets/SocketInternal.h"

#include <utility> // std::exchange

namespace Engine
{
    TcpSocket::~TcpSocket()
    {
        Close();
    }

    TcpSocket::TcpSocket(TcpSocket&& Other) noexcept
        : Handle(std::exchange(Other.Handle, InvalidSocketHandle))
    {
    }

    TcpSocket& TcpSocket::operator=(TcpSocket&& Other) noexcept
    {
        if (this != &Other)
        {
            Close();
            Handle = std::exchange(Other.Handle, InvalidSocketHandle);
        }

        return *this;
    }

    bool TcpSocket::Connect(const IpEndpoint& Remote, int TimeoutMs)
    {
        Close();

        const SOCKET NewSocket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (NewSocket == INVALID_SOCKET)
        {
            return false;
        }

        // connect() normal puede bloquear ~20 segundos si el servidor no responde. Lo hacemos
        // en modo NO bloqueante (FIONBIO = 1) y esperamos nosotros como maximo TimeoutMs.
        u_long bNonBlocking = 1;
        ioctlsocket(NewSocket, FIONBIO, &bNonBlocking);

        const sockaddr_in Address = ToSockAddr(Remote);
        const int ConnectResult = ::connect(NewSocket, reinterpret_cast<const sockaddr*>(&Address), sizeof(Address));

        if (ConnectResult == SOCKET_ERROR)
        {
            // WSAEWOULDBLOCK = "estoy conectando, aun no ha terminado": es lo normal en modo no bloqueante.
            if (WSAGetLastError() != WSAEWOULDBLOCK)
            {
                ::closesocket(NewSocket);
                return false;
            }

            // Una conexion terminada (bien o mal) se anuncia como "se puede escribir".
            WSAPOLLFD PollInfo{};
            PollInfo.fd = NewSocket;
            PollInfo.events = POLLWRNORM;
            if (WSAPoll(&PollInfo, 1, TimeoutMs) <= 0)
            {
                ::closesocket(NewSocket); // Se agoto el tiempo o hubo error.
                return false;
            }

            // Hay que preguntar si "terminada" significa "con exito" o "rechazada".
            int SocketError = 0;
            int ErrorLength = sizeof(SocketError);
            getsockopt(NewSocket, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&SocketError), &ErrorLength);
            if (SocketError != 0 || (PollInfo.revents & (POLLERR | POLLHUP)) != 0)
            {
                ::closesocket(NewSocket);
                return false;
            }
        }

        // Volvemos a modo bloqueante: el resto del codigo solo lee cuando WaitReadable avisa.
        bNonBlocking = 0;
        ioctlsocket(NewSocket, FIONBIO, &bNonBlocking);

        Handle = static_cast<SocketHandle>(NewSocket);
        SetNoDelay();
        return true;
    }

    bool TcpSocket::Listen(std::uint16_t Port, int Backlog)
    {
        Close();

        const SOCKET NewSocket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (NewSocket == INVALID_SOCKET)
        {
            return false;
        }

        sockaddr_in Local{};
        Local.sin_family = AF_INET;
        Local.sin_addr.s_addr = htonl(INADDR_ANY);
        Local.sin_port = htons(Port);

        if (::bind(NewSocket, reinterpret_cast<const sockaddr*>(&Local), sizeof(Local)) == SOCKET_ERROR
            || ::listen(NewSocket, Backlog) == SOCKET_ERROR)
        {
            ::closesocket(NewSocket);
            return false;
        }

        Handle = static_cast<SocketHandle>(NewSocket);
        return true;
    }

    TcpSocket TcpSocket::Accept(IpEndpoint& OutRemote)
    {
        sockaddr_in From{};
        int FromLength = sizeof(From);

        const SOCKET ClientSocket = ::accept(static_cast<SOCKET>(Handle), reinterpret_cast<sockaddr*>(&From), &FromLength);

        TcpSocket Result;
        if (ClientSocket != INVALID_SOCKET)
        {
            Result.Handle = static_cast<SocketHandle>(ClientSocket);
            Result.SetNoDelay();
            OutRemote = FromSockAddr(From);
        }

        return Result;
    }

    void TcpSocket::Close()
    {
        if (Handle != InvalidSocketHandle)
        {
            // shutdown avisa al otro extremo de que cerramos antes de liberar el socket.
            ::shutdown(static_cast<SOCKET>(Handle), SD_BOTH);
            ::closesocket(static_cast<SOCKET>(Handle));
            Handle = InvalidSocketHandle;
        }
    }

    bool TcpSocket::IsOpen() const
    {
        return Handle != InvalidSocketHandle;
    }

    SocketHandle TcpSocket::GetHandle() const
    {
        return Handle;
    }

    bool TcpSocket::SendAll(const std::uint8_t* Data, int Size)
    {
        int TotalSent = 0;
        while (TotalSent < Size)
        {
            const int Sent = ::send(static_cast<SOCKET>(Handle), reinterpret_cast<const char*>(Data + TotalSent), Size - TotalSent, 0);
            if (Sent == SOCKET_ERROR)
            {
                return false;
            }

            TotalSent += Sent;
        }

        return true;
    }

    int TcpSocket::Receive(std::uint8_t* Buffer, int Capacity)
    {
        return ::recv(static_cast<SOCKET>(Handle), reinterpret_cast<char*>(Buffer), Capacity, 0);
    }

    void TcpSocket::SetNoDelay()
    {
        // Igual que en UdpSocket::Open: esta opcion se guarda en el socket, afecta solo a este
        // socket y se pierde al cerrarlo.
        // (Aqui NO desactivamos WSAECONNRESET como en UDP: en TCP ese error es legitimo, significa
        // "el otro extremo ha cerrado la conexion" y necesitamos enterarnos.)
        const BOOL bNoDelay = TRUE;
        ::setsockopt(static_cast<SOCKET>(Handle), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&bNoDelay), sizeof(bNoDelay));
    }
}
