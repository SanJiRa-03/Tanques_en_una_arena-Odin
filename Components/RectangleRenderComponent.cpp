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
        : RenderComponent(InOwner)
        , Shape(sf::Vector2f(Size, Size))
    {
        // Las llaves { } construyen el sf::Vector2f que espera setOrigin a partir de dos floats.
        // El origen en el centro hace que posicion y rotacion se apliquen desde el centro.
        Shape.setOrigin({ Size / 2.0f, Size / 2.0f });
        Shape.setFillColor(Color);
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
