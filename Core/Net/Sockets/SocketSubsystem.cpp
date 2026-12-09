#include "Core/Net/Sockets/SocketSubsystem.h"
#include "Core/Net/Sockets/SocketInternal.h"

#include <cstdio>

namespace Engine
{
    namespace
    {
        // Contador de usos. Solo se toca desde el hilo principal (Initialize/Shutdown se llaman
        // al arrancar y cerrar el NetDriver), por eso no necesita ser atomico.
        int InitializeCount = 0;
    }

    bool SocketSubsystem::Initialize()
    {
        if (InitializeCount == 0)
        {
            // WSA = Windows Sockets API (ver UdpSocket::Open). A diferencia de UNIX, en Windows hay que
            // "encender" la libreria antes de usar cualquier socket: WSAStartup. Al terminar, WSACleanup.
            WSADATA Data{};
            const int Result = WSAStartup(MAKEWORD(2, 2), &Data); // Pedimos Winsock version 2.2.
            if (Result != 0)
            {
                std::printf("[Net] WSAStartup fallo (%d)\n", Result);
                return false;
            }
        }

        ++InitializeCount;
        return true;
    }

    void SocketSubsystem::Shutdown()
    {
        if (InitializeCount == 0)
        {
            return;
        }

        --InitializeCount;
        if (InitializeCount == 0)
        {
            WSACleanup();
        }
    }

    bool SocketSubsystem::WaitReadable(const std::vector<SocketHandle>& Handles, int TimeoutMs, std::vector<bool>& OutReadable)
    {
        // WSAPOLLFD: "vigila este socket y avisame de estos eventos".
        std::vector<WSAPOLLFD> PollList(Handles.size());
        for (std::size_t Index = 0; Index < Handles.size(); ++Index)
        {
            PollList[Index].fd = static_cast<SOCKET>(Handles[Index]);
            PollList[Index].events = POLLRDNORM; // "hay datos normales para leer".
            PollList[Index].revents = 0;
        }

        // Se duerme hasta que pase algo o venza el tiempo. Mientras duerme no consume CPU.
        const int Result = WSAPoll(PollList.data(), static_cast<ULONG>(PollList.size()), TimeoutMs);
        if (Result == SOCKET_ERROR)
        {
            return false;
        }

        OutReadable.assign(Handles.size(), false);
        for (std::size_t Index = 0; Index < Handles.size(); ++Index)
        {
            // Tambien contamos HUP (el otro lado cerro) y ERR como "legible": al intentar leer,
            // recv devolvera 0 o error y asi nos enteramos de que hay que cerrar la conexion.
            OutReadable[Index] = (PollList[Index].revents & (POLLRDNORM | POLLHUP | POLLERR)) != 0;
        }

        return true;
    }

    int SocketSubsystem::GetLastErrorCode()
    {
        return WSAGetLastError();
    }
}
