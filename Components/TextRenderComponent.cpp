#include "Components/TextRenderComponent.h"
#include "Core/Actor.h"

#include <SFML/Graphics/RenderWindow.hpp>

namespace Engine
{
    TextRenderComponent::TextRenderComponent(Actor& InOwner, std::shared_ptr<const sf::Font> InFont, unsigned int InCharacterSize, const sf::Color& InColor)
        : RenderComponent(InOwner)
        , Font(std::move(InFont)) //Primero la fuente (con std::move, porque el shared_ptr me llega por valor para guardarlo)...
        , Text(*Font, "", InCharacterSize) //...y luego el texto que la usa. En SFML 3 un sf::Text necesita su fuente desde que se crea.
    {
        Text.setFillColor(InColor);
    }

    void TextRenderComponent::SetText(const std::string& Utf8Text)
    {
        //sf::String::fromUtf8 entiende bien las letras con tilde, que en UTF-8 ocupan 2 bytes.
        Text.setString(sf::String::fromUtf8(Utf8Text.begin(), Utf8Text.end()));

        //Vuelvo a centrar el origen cada vez que cambia el texto porque cambia su tamaño, igual que el engine centra las formas con setOrigin.
        const sf::FloatRect Bounds = Text.getLocalBounds();
        Text.setOrigin({ Bounds.position.x + Bounds.size.x / 2.0f, Bounds.position.y + Bounds.size.y / 2.0f });
    }

    void TextRenderComponent::SetFillColor(const sf::Color& NewColor)
    {
        Text.setFillColor(NewColor);
    }

    void TextRenderComponent::Render(sf::RenderWindow& Window)
    {
        //Como en CircleRenderComponent: dibujo en la posición de mundo del actor, pasada al vector de SFML.
        const Vector2 WorldPosition = GetOwner().GetWorldPosition();
        Text.setPosition({ WorldPosition.X, WorldPosition.Y });
        Window.draw(Text);
    }
}
