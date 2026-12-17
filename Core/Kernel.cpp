#include "Core/Kernel.h"
#include "Core/GameMode.h"
#include "Core/Net/NetDriver.h"

#ifdef CLIENT
#include "Core/InputManager.h"

// Aqui si se incluye SFML completo (en el .cpp, no en el .h).
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#endif

#ifdef SERVER
#include <atomic>
#include <chrono>
#include <thread>

#include <windows.h>
#include <timeapi.h> // timeBeginPeriod / timeEndPeriod (winmm.lib, ya enlazada)
#endif

namespace Engine
{
#ifdef SERVER
    namespace
    {
        // Bandera "hay que parar". La escribe OTRO hilo (Windows ejecuta el manejador de Ctrl+C en un
        // hilo propio) y la lee el bucle principal: por eso es atomica.
        std::atomic<bool> bStopRequested{ false };

        // BOOL WINAPI = firma que exige Windows para este tipo de manejador.
        BOOL WINAPI ConsoleControlHandler(DWORD /*ControlType*/)
        {
            bStopRequested = true;
            return TRUE; // TRUE = "ya me encargo yo": evita que Windows mate el proceso de golpe.
        }

        // Ritmo fijo del servidor: sin ventana ni vsync nada lo frena, y sin pausa el bucle
        // consumiria el 100% de un nucleo.
        constexpr std::chrono::microseconds ServerTickInterval{ 16667 }; // ~60 Hz
    }
#endif

#ifdef CLIENT
    // La ventana se crea en la lista de inicializacion con make_unique. sf::VideoMode({ Width, Height })
    // usa llaves para construir el sf::Vector2u (tamano) que pide SFML.
    Kernel::Kernel(const std::string& Title, unsigned int Width, unsigned int Height)
        : Window(std::make_unique<sf::RenderWindow>(sf::VideoMode({ Width, Height }), Title))
#endif
#ifdef SERVER
    Kernel::Kernel()
#endif
    {
#ifdef CLIENT
        // Sin esto, mantener una tecla pulsada generaria varios KeyPressed seguidos
        // (repeticion de teclado del SO) y "just pressed" dejaria de ser fiable.
        // "->" porque Window es un puntero (unique_ptr).
        Window->setKeyRepeatEnabled(false);

        // Con varias ventanas del juego abiertas a la vez (varios clientes en el mismo PC)
        // conviene no quemar la CPU dibujando sin limite.
        Window->setFramerateLimit(60);

        // *Window: desreferenciar el puntero para pasar la ventana como referencia.
        InputManager::Create(*Window);
#endif
#ifdef SERVER
        // Ctrl+C / cerrar la consola -> pedimos parar el bucle en vez de matar el proceso, y asi los
        // destructores (hilos de red, sockets) se ejecutan con normalidad.
        SetConsoleCtrlHandler(ConsoleControlHandler, TRUE);

        // Por defecto el temporizador de Windows tiene ~15 ms de precision, demasiado burda para
        // dormir 16 ms con exactitud. Pedimos 1 ms (se deshace en el destructor).
        timeBeginPeriod(1);
#endif

        // Red: el NetDriver mueve bytes; el GameMode decide que hacer con ellos. Los eventos que el
        // NetDriver no consume solo (conexiones, spawns...) se los entrega al GameMode con esta lambda.
        // Mode es un unique_ptr, asi que .get() da el puntero crudo que captura la lambda.
        Network = std::make_unique<NetDriver>();
        Mode = std::make_unique<GameMode>(MainScene, *Network);
        GameMode* ModePointer = Mode.get();
        Network->SetEventHandler([ModePointer](const NetEvent& Event) { ModePointer->HandleNetEvent(Event); });
    }

    // Definido aqui (donde todos los tipos ya son completos) para que unique_ptr pueda borrarlos.
#ifdef SERVER
    Kernel::~Kernel()
    {
        // Antes de los miembros: los destruye el compilador DESPUES de este cuerpo.
        timeEndPeriod(1);
    }
#endif
#ifdef CLIENT
    Kernel::~Kernel() = default;
#endif

#ifdef SERVER
    bool Kernel::StartServer(std::uint16_t Port)
    {
        return Network->InitAsServer(Port);
    }
#endif

#ifdef CLIENT
    bool Kernel::StartClient(const std::string& ServerHost, std::uint16_t ServerPort)
    {
        return Network->InitAsClient(ServerHost, ServerPort);
    }
#endif

    bool Kernel::ShouldRun() const
    {
#ifdef CLIENT
        return Window->isOpen();
#endif
#ifdef SERVER
        return !bStopRequested;
#endif
    }

    void Kernel::Run()
    {
        // Bucle principal: un frame por iteracion.
        // Cliente:  RED (leer) -> eventos de ventana -> logica -> dibujo -> RED (enviar).
        // Servidor: RED (leer) -> logica -> RED (enviar), sin eventos ni dibujo.
        // Todo esto ocurre en el hilo principal; la red real (sockets) vive en otros hilos y solo
        // se comunica con este a traves de colas (ver NetDriver.h).
        while (ShouldRun())
        {
#ifdef SERVER
            const std::chrono::steady_clock::time_point FrameStart = std::chrono::steady_clock::now();
#endif
            // GameClock.Tick() avanza el RELOJ (clase GameTime); Tick(DeltaTime) mas abajo hace
            // avanzar el MUNDO. Mismo nombre, clases distintas.
            GameClock.Tick();
            // const: el valor no cambia durante este frame.
            const float DeltaTime = GameClock.GetDeltaTime();

            // PRIMER paso: leer la cola concurrente. Asi el mundo se actualiza con lo ultimo que
            // llego de la red (nuevos jugadores, posiciones...) ANTES de simular el frame.
            Network->TickDispatch();

#ifdef CLIENT
            ProcessEvents();
#endif
            Tick(DeltaTime);
#ifdef CLIENT
            Render();
#endif

            // ULTIMO paso: replicar el estado y entregar los mensajes a los hilos de red, ya con
            // las posiciones definitivas de este frame.
            Network->TickFlush(DeltaTime);

#ifdef SERVER
            // El cliente se frena solo (setFramerateLimit en la ventana); el servidor tiene que
            // dormir lo que le sobre hasta completar su ciclo de ~16,7 ms.
            std::this_thread::sleep_until(FrameStart + ServerTickInterval);
#endif
        }
    }

#ifdef CLIENT
    void Kernel::ProcessEvents()
    {
        InputManager::Instance().ProcessEvents();

        if (InputManager::Instance().IsCloseRequested())
        {
            Window->close();
        }
    }

    void Kernel::Render()
    {
        Window->clear();
        // *Window: Render espera una REFERENCIA a la ventana, y Window es un puntero.
        MainScene.Render(*Window);
        Window->display();
    }
#endif

    void Kernel::Tick(float DeltaTime)
    {
        MainScene.Tick(DeltaTime);

#ifdef SERVER
        //[CAMBIO TANQUES] Las reglas que van con el tiempo (impactos, reapariciones, revancha). Solo en el servidor, que es quien decide.
        //Las llamo después de recorrer el árbol, así el GameMode puede crear y destruir balas sin tocar el vector de hijos mientras se recorre (el aviso del apartado 4.3 del enunciado).
        Mode->Tick(DeltaTime);
#endif
    }

    Scene& Kernel::GetScene()
    {
        return MainScene;
    }

    const Scene& Kernel::GetScene() const
    {
        return MainScene;
    }

    const GameTime& Kernel::GetTime() const
    {
        return GameClock;
    }
}
