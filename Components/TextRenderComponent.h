#pragma once

#include "Components/RenderComponent.h"

//Los incluyo enteros porque guardo un sf::Text por valor y el compilador necesita saber cuánto ocupa.
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>

#include <memory>
#include <string>

namespace Engine
{
    //[CAMBIO TANQUES] Componente propio (extra de texto en pantalla): dibuja un texto centrado en su actor. Lo usa el HUD para el marcador, los avisos y el ganador.
    //Hereda de RenderComponent como CircleRenderComponent y RectangleRenderComponent, así el engine lo dibuja con todo lo demás sin tocar el Render.
    //La fuente: un sf::Text solo guarda un puntero a su sf::Font, así que la fuente tiene que vivir más que los textos.
    //Como la usan varios textos, va en un std::shared_ptr y se borra cuando deja de usarla el último. Es el único sitio del proyecto donde hay propiedad compartida.
    //const porque nadie cambia la fuente después de cargarla.
    class TextRenderComponent : public RenderComponent
    {
    public:
        TextRenderComponent(Actor& InOwner, std::shared_ptr<const sf::Font> InFont, unsigned int InCharacterSize, const sf::Color& InColor = sf::Color::White);

        //El texto se lee como UTF-8. Los textos del juego los escribí sin tildes para no depender de cómo guarde Visual Studio los ficheros, pero el componente las aceptaría.
        void SetText(const std::string& Utf8Text);
        void SetFillColor(const sf::Color& NewColor);

        void Render(sf::RenderWindow& Window) override;

    private:
        //El orden importa: los miembros se crean en el orden en que están declarados y se destruyen al revés. Font va antes que Text para crearse antes y destruirse después.
        std::shared_ptr<const sf::Font> Font;
        sf::Text Text;
    };
}
