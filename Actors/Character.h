#pragma once

#include "Core/Actor.h"

#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    // Actor de conveniencia: un Actor con un CircleRenderComponent ya anadido.
    // Su movimiento lo decide quien lo controle:
    //   - en local, un PlayerController (rol AutonomousProxy / Authority);
    //   - si es la copia de un jugador remoto (rol SimulatedProxy), el propio Character se
    //     acerca a la posicion que le ha comunicado el servidor (ver OnTick).
    // Igual que Cube: hereda destructor virtual y copia prohibida de Actor sin repetirlos.
    class Character : public Actor
    {
    public:
        Character(std::string InName, float Radius, const sf::Color& Color = sf::Color::White);

        // Declarar OnTick hace que HasCustomOnTick<Character> sea true: ahora SI se recorre cada
        // frame. Publico por el mismo motivo que en PlayerController (ver HasCustomOnTick en Actor.h).
        void OnTick(float DeltaTime) override;
    };
}
