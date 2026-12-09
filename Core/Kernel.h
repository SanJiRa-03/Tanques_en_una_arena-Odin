#pragma once

#include "Core/GameTime.h"
#include "Core/Net/NetConfig.h"
#include "Core/Scene.h"

#include <cstdint>
#include <memory>
#include <string>

// Forward declaration: asi este .h no incluye los headers (pesados) de SFML. Consecuencia:
// como Window es un unique_ptr a un tipo INCOMPLETO aqui, el destructor de Kernel no puede
// generarse en este fichero (ver ~Kernel mas abajo).
// Solo el CLIENTE tiene ventana: el servidor es un programa de consola, sin SFML de ventana/render.
#ifdef CLIENT
namespace sf
{
    class RenderWindow;
}
#endif

namespace Engine
{
    // Mismo truco con NetDriver y GameMode: tipos incompletos aqui, completos en Kernel.cpp.
    class NetDriver;
    class GameMode;

    // Nucleo del engine y bucle principal.
    //   CLIENT: crea la ventana y ejecuta  red -> eventos -> tick -> render -> red.
    //   SERVER: sin ventana (headless):    red -> tick -> red, a un ritmo fijo de 60 Hz.
    class Kernel
    {
    public:
        // Cada configuracion tiene su propio constructor (el compilador solo ve uno de los dos).
#ifdef CLIENT
        // Sin "explicit": 3 parametros obligatorios. El titulo va como "const std::string&":
        // solo se lee para crear la ventana, no se guarda (a diferencia del nombre de Actor,
        // que va por valor porque SE GUARDA).
        Kernel(const std::string& Title, unsigned int Width, unsigned int Height);
#endif
#ifdef SERVER
        // El servidor no necesita titulo ni tamano: no hay ventana.
        Kernel();
#endif

        // Destructor declarado AQUI pero definido (= default) en Kernel.cpp. Un unique_ptr
        // necesita ver el tipo completo (NetDriver, GameMode, sf::RenderWindow...) en el sitio donde
        // se instancia su destructor; si lo generara el compilador aqui, donde el tipo esta
        // incompleto, daria error. No es virtual: nadie hereda de Kernel (a diferencia de Actor y Component).
        ~Kernel();

        // Copia prohibida: posee la red (y la ventana en el cliente) y no tiene sentido duplicar el motor.
        // unique_ptr ya la impediria; se borra explicitamente para dejar clara la intencion.
        // (Tampoco es movible: declarar la copia desactiva el movimiento automatico.)
        Kernel(const Kernel&) = delete;
        Kernel& operator=(const Kernel&) = delete;

        // Arranca la red. Cada configuracion (ver NetConfig.h) tiene SU funcion: el .exe del
        // servidor no contiene StartClient, y el del cliente no contiene StartServer.
#ifdef SERVER
        bool StartServer(std::uint16_t Port);
#endif
#ifdef CLIENT
        bool StartClient(const std::string& ServerHost, std::uint16_t ServerPort);
#endif

        void Run();

        Scene& GetScene();
        const Scene& GetScene() const;

        // Solo version const: desde fuera se puede LEER el reloj, no manipularlo.
        const GameTime& GetTime() const;

    private:
        // El bucle sigue mientras esto sea true. Cliente: la ventana esta abierta.
        // Servidor: nadie ha pedido parar (Ctrl+C o cerrar la consola).
        bool ShouldRun() const;

#ifdef CLIENT
        void ProcessEvents();
        void Render();
#endif
        void Tick(float DeltaTime);

#ifdef CLIENT
        // unique_ptr (no valor): permite no incluir SFML en este .h (ver arriba). Posee la ventana.
        std::unique_ptr<sf::RenderWindow> Window;
#endif

        // Por VALOR (el objeto vive dentro de Kernel, sin heap): Scene si esta definido por completo.
        Scene MainScene;
        GameTime GameClock;

        // unique_ptr por el mismo motivo que Window (tipo incompleto en este .h).
        // Orden importante: se destruyen al reves de como se declaran, asi el GameMode muere
        // primero, luego el NetDriver (que PARA sus hilos) y por ultimo la Scene.
        std::unique_ptr<NetDriver> Network;
        std::unique_ptr<GameMode> Mode;
    };
}
