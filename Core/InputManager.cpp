#include "Core/InputManager.h"

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

#include <optional> // std::optional: SFML devuelve "un evento, o nada" si la cola esta vacia.

namespace Engine
{
    // Los miembros static se DEFINEN (reservan memoria) una sola vez, fuera de la clase.
    sf::RenderWindow* InputManager::PendingWindow = nullptr;

    void InputManager::Create(sf::RenderWindow& InWindow)
    {
        // "&InWindow" = direccion de la ventana: como queremos guardarlo en un puntero,
        //  utilizamos & para pasarlo de referencia a puntero.
        PendingWindow = &InWindow;
    }

    InputManager& InputManager::Instance()
    {
        // Variable static LOCAL (patron singleton): se construye una sola vez, la primera vez
        // que se llama a esta funcion, y vive hasta que termina el programa. C++ garantiza que esta
        // inicializacion es segura entre hilos. *PendingWindow desreferencia el puntero a referencia.
        static InputManager SingletonInstance(*PendingWindow);
        return SingletonInstance;
    }

    InputManager::InputManager(sf::RenderWindow& InWindow)
        : Window(InWindow)
    {
    }

    void InputManager::ProcessEvents()
    {
        // "Just pressed/released" solo es valido durante el frame en que ocurre.
        KeysJustPressed.fill(false);
        KeysJustReleased.fill(false);

        // pollEvent devuelve un std::optional<sf::Event>: nullptr cuando no quedan eventos.
        // La condicion del while es "true" mientras el optional contenga un evento.
        // (Con "const std::optional" el tipo se deduce solo; seria std::optional<sf::Event>.)
        while (const std::optional Event = Window.pollEvent())
        {
            // "->" accede al sf::Event que hay DENTRO del optional. is<T>() pregunta que tipo es.
            if (Event->is<sf::Event::Closed>())
            {
                // necesitamos cerrar la ventana y terminar la ejecucion, pero dejamos que lo haga la
                // clase Kernel
                bCloseRequested = true;
            }
            // getIf<T>() devuelve un puntero al evento si es de ese tipo, o nullptr si no
            // (declarar la variable dentro del "else if" limita su alcance a ese bloque).
            else if (const sf::Event::KeyPressed* KeyPressed = Event->getIf<sf::Event::KeyPressed>())
            {
                if (KeyPressed->code != sf::Keyboard::Key::Unknown)
                {
                    // sf::Keyboard::Key es un "enum class": no se convierte solo a numero, hay
                    // que pedirlo con static_cast. Se usa como posicion dentro del array.
                    const std::size_t Index = static_cast<std::size_t>(KeyPressed->code);
                    if (!KeysHeld[Index])
                    {
                        KeysJustPressed[Index] = true;
                    }
                    KeysHeld[Index] = true;
                }
            }
            else if (const sf::Event::KeyReleased* KeyReleased = Event->getIf<sf::Event::KeyReleased>())
            {
                if (KeyReleased->code != sf::Keyboard::Key::Unknown)
                {
                    const std::size_t Index = static_cast<std::size_t>(KeyReleased->code);
                    KeysHeld[Index] = false;
                    KeysJustReleased[Index] = true;
                }
            }
        }
    }

    // Las tres consultas comparten estructura. "Unknown" vale -1: convertirlo a indice del array
    // daria un numero enorme (conversion int a uint) y leeriamos fuera de limites (comportamiento indefinido).
    bool InputManager::IsKeyHeld(sf::Keyboard::Key Key) const
    {
        if (Key == sf::Keyboard::Key::Unknown)
        {
            return false;
        }

        return KeysHeld[static_cast<std::size_t>(Key)];
    }

    bool InputManager::IsKeyJustPressed(sf::Keyboard::Key Key) const
    {
        if (Key == sf::Keyboard::Key::Unknown)
        {
            return false;
        }

        return KeysJustPressed[static_cast<std::size_t>(Key)];
    }

    bool InputManager::IsKeyJustReleased(sf::Keyboard::Key Key) const
    {
        if (Key == sf::Keyboard::Key::Unknown)
        {
            return false;
        }

        return KeysJustReleased[static_cast<std::size_t>(Key)];
    }

    bool InputManager::IsCloseRequested() const
    {
        return bCloseRequested;
    }
}
