#pragma once

#include "Core/Actor.h"

#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    // Actor de conveniencia: un Actor con un CircleRenderComponent ya anadido.
    // Su movimiento lo decide quien lo controle:
    //   - en local, un PlayerController (rol AutonomousProxy / Authority);
    //   - si es la copia de un jugador remoto (rol SimulatedProxy), su ReplicatedMovementComponent
    //     lo acerca suavemente a la posicion que le ha comunicado el servidor.
    // Igual que Cube: hereda destructor virtual y copia prohibida de Actor sin repetirlos.
    //
    // [CAMBIO TANQUES] Antes la interpolacion estaba escrita a mano en Character::OnTick. Ahora
    // vive en ReplicatedMovementComponent, que reutilizan tambien los proyectiles. Character ya
    // no declara OnTick (no tiene logica propia); su componente si se recorre cada frame.
    // En este juego se usa a traves de su subclase Tank.
    class Character : public Actor
    {
    public:
        Character(std::string InName, float Radius, const sf::Color& Color = sf::Color::White);
    };
}
