// #include "..." (comillas) = ficheros de nuestro proyecto.
// #include <...> (angulares) = libreria estandar o librerias externas (SFML...).
#include "Core/Kernel.h"
#include "Core/Net/NetProtocol.h"
//[CAMBIO TANQUES] Ya no incluyo "Actors/Cube.h" porque el cubo de prueba no se crea (ver más abajo).

#include <cstdio>
#include <cstdlib> // std::atoi
#include <memory>  // std::unique_ptr y std::make_unique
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
    //[CAMBIO TANQUES] Solo he cambiado el texto de la consola del servidor y el título de la ventana por el nombre del juego.
#ifdef SERVER
    Engine::Kernel GameKernel;
    std::printf("Tanques Rebote - Servidor (Ctrl+C para cerrar)\n");
#endif
#ifdef CLIENT
    Engine::Kernel GameKernel("Tanques Rebote: El Rey de la Arena", 800, 600);
#endif

    //[CAMBIO TANQUES] Este bloque del proyecto base creaba un cubo de prueba. Lo quité porque ahora el escenario es la Arena, que la monta el GameMode, y así main.cpp solo arranca.
    //Dejo los comentarios originales del bloque para que se vea lo que había:
    // Escenario compartido: un cubo fijo. Se crea igual en servidor y clientes (es un actor NO
    // replicado: nadie lo mueve, asi que cada maquina lo crea por su cuenta). El servidor lo
    // mantiene aunque no lo dibuje: sera util cuando haya colisiones.
    // make_unique crea el Cube en el heap y devuelve un unique_ptr
    // "->" accede a un miembro a traves de un puntero (equivale a (*CubeActor).GetTransform()).
    // Un unique_ptr no se puede copiar (solo puede haber un dueño): std::move TRANSFIERE la
    // propiedad al arbol de escena.

    // Los jugadores (Character) NO se crean aqui: los crea el GameMode cuando alguien se conecta.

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
