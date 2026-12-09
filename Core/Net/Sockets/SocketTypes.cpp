#include "Core/Net/Sockets/SocketTypes.h"
#include "Core/Net/Sockets/SocketInternal.h"

#include <cstdio> // snprintf

namespace Engine
{
    bool IpEndpoint::TryResolve(const std::string& Host, std::uint16_t InPort, IpEndpoint& OutEndpoint)
    {
        // Requiere que Winsock este inicializado (SocketSubsystem::Initialize).
        addrinfo Hints{};
        Hints.ai_family = AF_INET;       // Solo IPv4.
        Hints.ai_socktype = SOCK_STREAM; // Sin esto devolveria una entrada por cada tipo de socket.

        addrinfo* Result = nullptr;
        if (getaddrinfo(Host.c_str(), nullptr, &Hints, &Result) != 0 || Result == nullptr)
        {
            return false;
        }

        // ai_addr es un puntero generico (sockaddr*); sabemos que es IPv4, asi que lo
        // reinterpretamos como sockaddr_in para leer la IP.
        const sockaddr_in* Address = reinterpret_cast<const sockaddr_in*>(Result->ai_addr);
        OutEndpoint.Address = ntohl(Address->sin_addr.s_addr);
        OutEndpoint.Port = InPort;

        // getaddrinfo reserva memoria por su cuenta: hay que devolverla.
        freeaddrinfo(Result);
        return true;
    }

    std::string IpEndpoint::ToString() const
    {
        char Text[32];
        std::snprintf(Text, sizeof(Text), "%u.%u.%u.%u:%u",
            static_cast<unsigned>((Address >> 24) & 0xFF),
            static_cast<unsigned>((Address >> 16) & 0xFF),
            static_cast<unsigned>((Address >> 8) & 0xFF),
            static_cast<unsigned>(Address & 0xFF),
            static_cast<unsigned>(Port));
        return Text;
    }
}
