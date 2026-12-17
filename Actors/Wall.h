#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    class ColliderComponent;

    // ACTOR PROPIO: una pared rectangular de la arena (borde o bloque del centro).
    //
    // NO replicado: nunca se mueve, asi que el servidor y cada cliente la crean igual por su
    // cuenta (dentro de la Arena). No tiene OnTick: no hace nada cada frame.
    //
    // Dibujo y colision son dos componentes distintos (cada uno con su responsabilidad):
    //   RectangleRenderComponent -> como se ve.
    //   ColliderComponent (caja) -> con que choca.
    class Wall : public Actor
    {
    public:
        Wall(std::string InName, const Vector2& InSize, const sf::Color& InColor);

        // Las paredes nunca cambian durante la partida: devolvemos una referencia CONST.
        const ColliderComponent& GetCollider() const;

    private:
        // Raw pointer NO propietario al componente (lo posee el vector Components del Actor).
        // Puntero y no referencia porque se asigna en el cuerpo del constructor, despues de
        // AddComponent. Vive exactamente lo mismo que la pared: nunca queda colgando.
        ColliderComponent* Collider = nullptr;
    };
}
