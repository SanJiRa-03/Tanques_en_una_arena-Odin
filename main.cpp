// #include "..." (comillas) = ficheros de nuestro proyecto.
// #include <...> (angulares) = libreria estandar o librerias externas (SFML...).
#include "Core/Kernel.h"
#include "Core/Net/NetProtocol.h"
#include "Actors/Cube.h"
#include "Actors/Proyectiles.h"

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
#ifdef SERVER
    Engine::Kernel GameKernel;
    std::printf("Odin Server (Ctrl+C para cerrar)\n");
#endif
#ifdef CLIENT
    Engine::Kernel GameKernel("Odin - CLIENT", 800, 600);
#endif

    // Escenario compartido: un cubo fijo. Se crea igual en servidor y clientes (es un actor NO
    // replicado: nadie lo mueve, asi que cada maquina lo crea por su cuenta). El servidor lo
    // mantiene aunque no lo dibuje: sera util cuando haya colisiones.
    // make_unique crea el Cube en el heap y devuelve un unique_ptr
    std::unique_ptr<Engine::Cube> CubeActor = std::make_unique<Engine::Cube>("Cube1", 100.0f, sf::Color::Red);

    // "->" accede a un miembro a traves de un puntero (equivale a (*CubeActor).GetTransform()).
    CubeActor->GetTransform().SetPosition({ 400.0f, 250.0f });

    // Un unique_ptr no se puede copiar (solo puede haber un dueño): std::move TRANSFIERE la
    // propiedad al arbol de escena.
    GameKernel.GetScene().GetRoot().AddChild(std::move(CubeActor));

    // Los jugadores (Character) NO se crean aqui: los crea el GameMode cuando alguien se conecta.

    //Creamos el proyectil:
    std::unique_ptr<Engine::Proyectiles> ProyectilActor = std::make_unique<Engine::Proyectiles>(Engine::Vector2 {1.0f,0.0f}, 100.f);
    ProyectilActor->GetTransform().SetPosition({50.0f, 300.0f});
    GameKernel.GetScene().GetRoot().AddChild(std::move(ProyectilActor));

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
