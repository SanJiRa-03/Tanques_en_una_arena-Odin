#include "Components/CircleRenderComponent.h"
#include "Core/Actor.h"

#include <SFML/Graphics/RenderWindow.hpp>

namespace Engine
{
    CircleRenderComponent::CircleRenderComponent(Actor& InOwner, float Radius, const sf::Color& Color)
        : RenderComponent(InOwner)
        , Shape(Radius)
    {
        // Origen en el centro del circulo (el radio es la distancia del borde al centro).
        Shape.setOrigin({ Radius, Radius });
        Shape.setFillColor(Color);
    }

    void CircleRenderComponent::Render(sf::RenderWindow& Window)
    {
        const Vector2 WorldPosition = GetOwner().GetWorldPosition();
        Shape.setPosition({ WorldPosition.X, WorldPosition.Y });
        Shape.setRotation(sf::degrees(GetOwner().GetTransform().GetRotation()));

        Window.draw(Shape);
    }

    //[CAMBIO TANQUES] Solo le paso el color nuevo a la forma de SFML (Shape).
    void CircleRenderComponent::SetFillColor(const sf::Color& NewColor)
    {
        Shape.setFillColor(NewColor);
    }
}
