#pragma once

#include "Core/Actor.h"

#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    // Actor de conveniencia: un Actor con un RectangleRenderComponent ya anadido.
    // Al ser SFML una libreria 2D, el "cubo" se representa como un cuadrado.
    //
    // "public Actor" = herencia publica: un Cube ES un Actor y puede usarse donde se espere uno.
    // No declara destructor, copia ni asignacion: hereda el destructor virtual y la copia
    // prohibida de Actor ("regla del cero": si no hay nada especial que hacer, no se escribe nada).
    class Cube : public Actor
    {
    public:
        // Sin "explicit": necesita al menos 2 argumentos. El nombre va por valor porque se
        // reenvia a Actor, que lo guarda (ver Actor::Actor).
        Cube(std::string InName, float Size, const sf::Color& Color = sf::Color::White);
    };
}
