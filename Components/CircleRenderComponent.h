#pragma once

#include "Components/RenderComponent.h"

// Completos porque sf::CircleShape se guarda por valor (ver RectangleRenderComponent.h).
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    // Dibuja al Actor propietario como un circulo. Lo usa Character para
    // representar a un personaje.
    // Mismo patron que RectangleRenderComponent: constructor propio (necesita Radius/Color),
    // sin destructor ni copia declarados (los hereda de Component) y Render con "override".
    class CircleRenderComponent : public RenderComponent
    {
    public:
        CircleRenderComponent(Actor& InOwner, float Radius, const sf::Color& Color = sf::Color::White);

        void Render(sf::RenderWindow& Window) override;

        //[CAMBIO TANQUES] Para cambiar el color durante la partida (el tanque se pone gris al caer).
        void SetFillColor(const sf::Color& NewColor);

    private:
        sf::CircleShape Shape;
    };
}
