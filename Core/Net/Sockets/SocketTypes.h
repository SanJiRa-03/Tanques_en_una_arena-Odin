#pragma once

#include <cstdint>
#include <string>

namespace Engine
{
    // Un "socket" es, en el fondo, un numero que el sistema operativo nos da para identificar un
    // extremo de comunicacion. En Windows es un SOCKET (= UINT_PTR). Lo guardamos como uintptr_t
    // para que ningun .h del motor tenga que incluir <winsock2.h> (que es enorme y choca con otros
    // headers de Windows). Solo los .cpp de Sockets/ lo incluyen.
    using SocketHandle = std::uintptr_t;

    // Valor que significa "no hay socket". Equivale a INVALID_SOCKET de Windows (todos los bits a 1).
    inline constexpr SocketHandle InvalidSocketHandle = ~static_cast<SocketHandle>(0);

    // Direccion de un extremo en la red: IP v4 + puerto. Agregado simple (como Vector2).
    struct IpEndpoint
    {
        std::uint32_t Address = 0; // IPv4 en orden "humano": 127.0.0.1 = 0x7F000001.
        std::uint16_t Port = 0;

        // Convierte un nombre ("localhost") o una IP en texto ("192.168.1.20") a IpEndpoint.
        // Devuelve false si no se puede resolver. Static: no necesita ningun IpEndpoint existente.
        static bool TryResolve(const std::string& Host, std::uint16_t InPort, IpEndpoint& OutEndpoint);

        std::string ToString() const; // "127.0.0.1:7777"
    };

    // Dos endpoints son iguales si coinciden IP y puerto. Funcion libre inline (como los
    // operadores de Vector2).
    inline bool operator==(const IpEndpoint& Lhs, const IpEndpoint& Rhs)
    {
        return Lhs.Address == Rhs.Address && Lhs.Port == Rhs.Port;
    }
}
