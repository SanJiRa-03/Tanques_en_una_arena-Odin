#include "Actors/Wall.h"
#include "Components/ColliderComponent.h"
#include "Components/RectangleRenderComponent.h"

namespace Engine
{
    Wall::Wall(std::string InName, const Vector2& InSize, const sf::Color& InColor)
        : Actor(std::move(InName))
    {
        //Uso el constructor con ancho y alto que añadí a RectangleRenderComponent, porque las paredes no son cuadradas.
        AddComponent<RectangleRenderComponent>(InSize, InColor);

        //AddComponent devuelve una referencia, y con "&" saco su dirección para guardarla.
        Collider = &AddComponent<ColliderComponent>(InSize);
    }

    const ColliderComponent& Wall::GetCollider() const
    {
        return *Collider; //Con * paso del puntero al objeto y lo devuelvo como referencia const.
    }
}
