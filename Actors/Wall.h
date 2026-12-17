#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    class ColliderComponent; //Solo guardo un puntero al collider, así que lo declaro aquí y el .h lo incluyo en el .cpp.

    //[CAMBIO TANQUES] Actor propio: una pared de la arena (un borde o un bloque del centro).
    //No se replica porque nunca se mueve; el servidor y cada cliente la crean igual dentro de la Arena.
    //No tiene OnTick porque no hace nada cada frame, así HasCustomOnTick<Wall> es false y no se le llama.
    //Separé el dibujo y la colisión en dos componentes: RectangleRenderComponent para cómo se ve y ColliderComponent para con qué choca.
    class Wall : public Actor
    {
    public:
        Wall(std::string InName, const Vector2& InSize, const sf::Color& InColor);

        //Las paredes no cambian en toda la partida, por eso devuelvo una referencia const.
        const ColliderComponent& GetCollider() const;

    private:
        //Puntero al componente; su dueño es el vector Components y vive lo mismo que la pared.
        //Es puntero y no referencia porque lo asigno en el cuerpo del constructor, después de AddComponent, y una referencia habría que inicializarla en la lista de inicialización.
        ColliderComponent* Collider = nullptr;
    };
}
