#pragma once

#include <SFML/Window/Keyboard.hpp> // Completo: usamos el enum sf::Keyboard::Key en las firmas.

#include <array>

namespace sf
{
    class RenderWindow;
}

namespace Engine
{
    // Centraliza toda la interaccion del usuario con la ventana (teclado,
    // cierre, y en el futuro raton u otros dispositivos).
    // Es un singleton: Create() enlaza la ventana una unica vez (lo hace Kernel
    // al arrancar); despues se accede siempre via Instance(), sin propagarlo por el Tick.
    class InputManager
    {
    public:
        // "static" = pertenece a la CLASE, no a un objeto: se llama InputManager::Instance().
        static void Create(sf::RenderWindow& InWindow);
        static InputManager& Instance();

        // Copia prohibida: un singleton debe ser UNICO; copiarlo duplicaria el estado de las teclas.
        // Se borran explicitamente (no hay unique_ptr que lo haga ya); en Transform, copiar es normal.
        // Constructor PRIVADO (abajo) + copia borrada: nadie puede crear mas instancias que la de Instance().
        InputManager(const InputManager&) = delete;
        InputManager& operator=(const InputManager&) = delete;

        // Consume los eventos pendientes de la ventana (enlazada en Create) y
        // actualiza el estado interno. No confundir con el Tick del grafo de escena.
        void ProcessEvents();

        // Todas "const": solo consultan estado, no lo modifican.
        // true mientras la tecla se mantiene pulsada (todos los frames que dura la pulsacion).
        bool IsKeyHeld(sf::Keyboard::Key Key) const;
        // true solo en el frame en que la tecla pasa de soltada a pulsada.
        bool IsKeyJustPressed(sf::Keyboard::Key Key) const;
        // true solo en el frame en que la tecla pasa de pulsada a soltada.
        bool IsKeyJustReleased(sf::Keyboard::Key Key) const;

        bool IsCloseRequested() const;

    private:
        // Constructor privado: solo el propio InputManager (en Instance) puede crearse.
        // "explicit" por tener un unico parametro (ver Actor::Actor).
        explicit InputManager(sf::RenderWindow& InWindow);

        // Miembro static: UNA sola variable compartida por toda la clase (se define en el .cpp).
        // Guarda la ventana entre Create() e Instance(). Es puntero porque empieza nulo y se asigna
        // despues; la referencia Window de abajo se liga de una vez al construir la instancia.
        static sf::RenderWindow* PendingWindow;

        // Referencia: la ventana existe siempre y no cambia (ver Component::Owner).
        sf::RenderWindow& Window;

        // std::array: tamano fijo conocido al compilar (KeyCount), sin heap. Un vector solo haria falta
        // si el tamano cambiara (como Actor::Children). "{}" pone todo a false al construirlo.
        std::array<bool, sf::Keyboard::KeyCount> KeysHeld{};
        std::array<bool, sf::Keyboard::KeyCount> KeysJustPressed{};
        std::array<bool, sf::Keyboard::KeyCount> KeysJustReleased{};
        bool bCloseRequested = false;
    };
}
