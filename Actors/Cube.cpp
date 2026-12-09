#include "Actors/Cube.h"
#include "Components/RectangleRenderComponent.h" // Completo: AddComponent<T> necesita conocer T para crearlo.

namespace Engine
{
    // Primero se construye la base (Actor) en la lista de inicializacion; despues se ejecuta
    // el cuerpo del constructor. std::move cede el texto sin copiarlo (InName no se usa mas).
    Cube::Cube(std::string InName, float Size, const sf::Color& Color)
        : Actor(std::move(InName))
    {
        // <RectangleRenderComponent> indica el tipo a crear; Size y Color se reenvian a su constructor.
        AddComponent<RectangleRenderComponent>(Size, Color);
    }
}
