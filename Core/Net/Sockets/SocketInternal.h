#pragma once

// HEADER INTERNO: solo lo incluyen los .cpp de la carpeta Sockets. Es el unico sitio que trae
// los headers de Windows para sockets; el resto del motor no sabe que existe Winsock.
// (WIN32_LEAN_AND_MEAN y NOMINMAX se definen en el proyecto: ver Odin.vcxproj.)
#include <winsock2.h>
#include <ws2tcpip.h>

#include "Core/Net/Sockets/SocketTypes.h"

namespace Engine
{
    // Convierte nuestro IpEndpoint al sockaddr_in que entiende Winsock.
    // htonl/htons ("host to network long/short") pasan de orden de bytes de la CPU (little-endian)
    // al de la red (big-endian). Ntohl/ntohs hacen el camino contrario.
    inline sockaddr_in ToSockAddr(const IpEndpoint& Endpoint)
    {
        sockaddr_in Result{};
        Result.sin_family = AF_INET;
        Result.sin_addr.s_addr = htonl(Endpoint.Address);
        Result.sin_port = htons(Endpoint.Port);
        return Result;
    }

    inline IpEndpoint FromSockAddr(const sockaddr_in& Address)
    {
        IpEndpoint Result;
        Result.Address = ntohl(Address.sin_addr.s_addr);
        Result.Port = ntohs(Address.sin_port);
        return Result;
    }
}
