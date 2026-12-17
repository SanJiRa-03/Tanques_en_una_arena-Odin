#include "Components/TextRenderComponent.h"
#include "Core/Actor.h"

#include <SFML/Graphics/RenderWindow.hpp>

namespace Engine
{
    TextRenderComponent::TextRenderComponent(Actor& InOwner, std::shared_ptr<const sf::Font> InFont, unsigned int InCharacterSize, const sf::Color& InColor)
        : RenderComponent(InOwner)
        , Font(std::move(InFont))           // Primero la fuente...
        , Text(*Font, "", InCharacterSize)  // ...y despues el texto que la usa.
    {
        Text.setFillColor(InColor);
    }

    void TextRenderComponent::SetText(const std::string& Utf8Text)
    {
        // sf::String::fromUtf8 interpreta bien los acentos (un std::string normal no sabe que
        // "a con tilde" ocupa 2 bytes en UTF-8).
        Text.setString(sf::String::fromUtf8(Utf8Text.begin(), Utf8Text.end()));

        // Re-centramos el origen cada vez que cambia el texto (cambia su tamano).
        const sf::FloatRect Bounds = Text.getLocalBounds();
        Text.setOrigin({ Bounds.position.x + Bounds.size.x / 2.0f, Bounds.position.y + Bounds.size.y / 2.0f });
    }

    void TextRenderComponent::SetFillColor(const sf::Color& NewColor)
    {
        Text.setFillColor(NewColor);
    }

    void TextRenderComponent::Render(sf::RenderWindow& Window)
    {
        const Vector2 WorldPosition = GetOwner().GetWorldPosition();
        Text.setPosition({ WorldPosition.X, WorldPosition.Y });
        Window.draw(Text);
    }
}
