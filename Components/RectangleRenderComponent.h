#pragma once

#include "Components/RenderComponent.h"
#include "Core/Vector2.h"

// Estos headers de SFML son necesarios aqui (completos) porque guardamos un sf::RectangleShape
// POR VALOR como miembro y el compilador necesita conocer su tamano.
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

namespace Engine
{
    // Dibuja al Actor propietario como un rectangulo. Al ser SFML una libreria
    // 2D, es lo que usa Cube para representarse (un "cubo" como cuadrado).
    class RectangleRenderComponent : public RenderComponent
    {
    public:
        // Escribe su PROPIO constructor (en vez de "using ...::...") porque necesita parametros
        // extra: Size y Color. Sin "explicit": exige al menos 2 argumentos (Owner y Size).
        // "const sf::Color&": referencia constante para no copiar. El "= sf::Color::White" por
        // defecto va solo en el .h.
        RectangleRenderComponent(Actor& InOwner, float Size, const sf::Color& Color = sf::Color::White);

        // [CAMBIO TANQUES] Sobrecarga para rectangulos NO cuadrados (paredes largas, barra de
        // vida, canon). El constructor de arriba (cuadrado) ahora delega en este.
        RectangleRenderComponent(Actor& InOwner, const Vector2& Size, const sf::Color& Color = sf::Color::White);

        // [CAMBIO TANQUES] Cambiar tamano y color en tiempo de juego (barra de vida que encoge,
        // tanque que se pone gris al caer). Re-centra el origen para seguir dibujando centrado.
        void SetSize(const Vector2& NewSize);
        void SetFillColor(const sf::Color& NewColor);

        // No declara Tick: usa el vacio heredado, asi que no se recorre.
        
        // "override": el compilador comprueba que realmente sobrescribe un metodo virtual de la
        // base (si nos equivocamos en el nombre o los parametros, da error en vez de crear un
        // metodo nuevo sin querer). 
        void Render(sf::RenderWindow& Window) override;

    private:
        sf::RectangleShape Shape;
    };
}
