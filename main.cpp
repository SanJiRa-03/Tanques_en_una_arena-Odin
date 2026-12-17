// #include "..." (comillas) = ficheros de nuestro proyecto.
// #include <...> (angulares) = libreria estandar o librerias externas (SFML...).
#include "Core/Kernel.h"
#include "Core/Net/NetProtocol.h"

#include <cstdio>
#include <cstdlib> // std::atoi
#include <string>

// main puede recibir los argumentos de la linea de comandos:
//   argc = cuantos hay (el primero, argv[0], es siempre el nombre del programa)
//   argv = array de textos con cada argumento
//
//   OdinServer.exe [puerto]
//   OdinClient.exe [ip_del_servidor] [puerto]
int main(int argc, char** argv)
{
    // #ifdef elige al compilar QUE Kernel se crea: el cliente abre una ventana; el servidor es un
    // programa de consola (headless) y no necesita ni titulo ni tamano.
#ifdef SERVER
    Engine::Kernel GameKernel;
    std::printf("Tanques Rebote - Servidor (Ctrl+C para cerrar)\n");
#endif
#ifdef CLIENT
    Engine::Kernel GameKernel("Tanques Rebote: El Rey de la Arena", 800, 600);
#endif

    // [CAMBIO TANQUES] Ya no se crea aqui el cubo de prueba: el escenario (la Arena con sus
    // paredes) lo monta el GameMode al construirse, igual en servidor y clientes. Los tanques
    // tampoco se crean aqui: los crea el GameMode cuando alguien se conecta. Asi main.cpp se
    // limita a arrancar.

#ifdef SERVER
    const std::uint16_t Port = (argc > 1) ? static_cast<std::uint16_t>(std::atoi(argv[1])) : Engine::DefaultServerPort;

    if (!GameKernel.StartServer(Port))
    {
        std::printf("No se pudo arrancar el servidor.\n");
        return 1;
    }
#endif

#ifdef CLIENT
    const std::string ServerHost = (argc > 1) ? argv[1] : "127.0.0.1";
    const std::uint16_t ServerPort = (argc > 2) ? static_cast<std::uint16_t>(std::atoi(argv[2])) : Engine::DefaultServerPort;

    if (!GameKernel.StartClient(ServerHost, ServerPort))
    {
        std::printf("No se pudo arrancar la red del cliente.\n");
        return 1;
    }
#endif

    GameKernel.Run();

    // En main, "return 0" es opcional (el compilador lo añade), pero se deja por claridad.
    // por convenio el numero que devuelve el return de main equivale al codigo de error que se ha producido
    // siendo 0 que todo ha ido bien
    return 0;
}
