#pragma once

#include "Components/RenderComponent.h"

// Completos: sf::Text se guarda POR VALOR como miembro.
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>

#include <memory>
#include <string>

namespace Engine
{
    // COMPONENTE PROPIO 5 (extra "texto en pantalla"): dibuja un texto centrado en la posicion
    // de su actor. Lo usa el HUD del cliente (marcador, avisos, ganador).
    //
    // PROPIEDAD DE LA FUENTE: un sf::Text solo guarda un puntero a su sf::Font, asi que la
    // fuente tiene que vivir MAS que todos los textos que la usan. Como la comparten varios
    // componentes (y el HUD), usamos std::shared_ptr: la fuente se destruye cuando muere el
    // ultimo que la usa, sea quien sea. Es el caso tipico de propiedad COMPARTIDA (con un solo
    // dueno claro bastaria unique_ptr). Es const: nadie modifica la fuente.
    class TextRenderComponent : public RenderComponent
    {
    public:
        TextRenderComponent(Actor& InOwner, std::shared_ptr<const sf::Font> InFont, unsigned int InCharacterSize, const sf::Color& InColor = sf::Color::White);

        // El texto se interpreta como UTF-8. El juego solo usa ASCII (como el resto del motor:
        // asi no depende de como guarde Visual Studio los acentos), pero el componente admite
        // acentos si algun dia se cargan textos desde un fichero.
        void SetText(const std::string& Utf8Text);
        void SetFillColor(const sf::Color& NewColor);

        void Render(sf::RenderWindow& Window) override;

    private:
        // ORDEN IMPORTANTE: los miembros se construyen en el orden en que se declaran (y se
        // destruyen al reves). Font va ANTES que Text: se crea primero y se destruye despues.
        std::shared_ptr<const sf::Font> Font;
        sf::Text Text;
    };
}
