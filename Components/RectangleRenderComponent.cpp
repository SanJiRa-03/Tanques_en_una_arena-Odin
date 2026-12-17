#include "Components/RectangleRenderComponent.h"
#include "Core/Actor.h" // Hace falta aqui (no en el .h) para llamar a metodos de Actor.

// Los headers pesados de SFML se incluyen en el .cpp siempre que se puede, para que compilar
// los demas ficheros sea mas rapido.
#include <SFML/Graphics/RenderWindow.hpp>

namespace Engine
{
    // Primero se construye la parte base (RenderComponent(InOwner), que reenvia a Component) y
    // luego los miembros, siempre en la lista de inicializacion. Un miembro de otra libreria
    // (sf::RectangleShape) se construye igual, pasandole los argumentos entre parentesis.
    RectangleRenderComponent::RectangleRenderComponent(Actor& InOwner, float Size, const sf::Color& Color)
        : RectangleRenderComponent(InOwner, Vector2{ Size, Size }, Color) // Constructor "delegado".
    {
    }

    // [CAMBIO TANQUES] Constructor general (ancho y alto distintos).
    // Primero se construye la parte base (RenderComponent(InOwner), que reenvia a Component) y
    // luego los miembros, siempre en la lista de inicializacion.
    RectangleRenderComponent::RectangleRenderComponent(Actor& InOwner, const Vector2& Size, const sf::Color& Color)
        : RenderComponent(InOwner)
        , Shape(sf::Vector2f(Size.X, Size.Y))
    {
        // El origen en el centro hace que posicion y rotacion se apliquen desde el centro.
        Shape.setOrigin({ Size.X / 2.0f, Size.Y / 2.0f });
        Shape.setFillColor(Color);
    }

    void RectangleRenderComponent::SetSize(const Vector2& NewSize)
    {
        Shape.setSize({ NewSize.X, NewSize.Y });
        Shape.setOrigin({ NewSize.X / 2.0f, NewSize.Y / 2.0f });
    }

    void RectangleRenderComponent::SetFillColor(const sf::Color& NewColor)
    {
        Shape.setFillColor(NewColor);
    }

    void RectangleRenderComponent::Render(sf::RenderWindow& Window)
    {
        // GetOwner() viene de la clase base Component. const: esta variable no cambia.
        const Vector2 WorldPosition = GetOwner().GetWorldPosition();
        Shape.setPosition({ WorldPosition.X, WorldPosition.Y });
        Shape.setRotation(sf::degrees(GetOwner().GetTransform().GetRotation()));

        Window.draw(Shape);
    }
}
