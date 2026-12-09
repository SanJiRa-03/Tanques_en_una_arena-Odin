#pragma once

#include "Core/Net/Sockets/SocketTypes.h"

#include <vector>

namespace Engine
{
    // Equivalente simplificado de ISocketSubsystem de Unreal: prepara y cierra la libreria de
    // sockets del sistema, y ofrece utilidades comunes a todos los sockets.
    //
    // Es una clase de funciones estaticas (no se instancia): no tiene estado propio que
    // guardar por objeto. En Windows hay que llamar a WSAStartup antes de usar sockets.
    class SocketSubsystem
    {
    public:
        // Se puede llamar varias veces: lleva la cuenta (la primera arranca Winsock). Cada
        // Initialize debe emparejarse con un Shutdown. SOLO desde el hilo principal.
        static bool Initialize();
        static void Shutdown();

        // Espera hasta TimeoutMs milisegundos a que ALGUNO de los sockets tenga algo que leer
        // (datos, una conexion entrante o un cierre). Asi un unico hilo vigila muchos sockets sin
        // bloquearse en uno concreto. En OutReadable[i] queda true si Handles[i] esta listo.
        // Devuelve false si hubo un error.
        static bool WaitReadable(const std::vector<SocketHandle>& Handles, int TimeoutMs, std::vector<bool>& OutReadable);

        // Ultimo error del sistema (WSAGetLastError), para los mensajes de log.
        static int GetLastErrorCode();
    };
}
