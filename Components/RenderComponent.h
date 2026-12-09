#pragma once

#include "Components/Component.h"

// Forward declaration: Render solo recibe una REFERENCIA a la ventana, no hace falta SFML completo.
namespace sf
{
    class RenderWindow;
}

namespace Engine
{
    // Componente base para cualquier cosa que se represente visualmente.
    // Actor::Render recorre sus componentes buscando RenderComponent (via
    // dynamic_cast) y llama a Render() en cada uno.
    class RenderComponent : public Component
    {
    public:
        // Hereda el constructor de Component (no necesita parametros propios).
        using Component::Component;

        // "= 0" = funcion virtual PURA: no tiene implementacion aqui y obliga a cada subclase a
        // darla. Hace que RenderComponent sea una clase ABSTRACTA (no se puede crear directamente,
        // solo sus derivadas). Aqui SI es pura (Component::Tick no): un RenderComponent que no
        // dibuja nada no tendria sentido. Por eso este fichero no necesita .cpp.
        virtual void Render(sf::RenderWindow& Window) = 0;
    };
}
