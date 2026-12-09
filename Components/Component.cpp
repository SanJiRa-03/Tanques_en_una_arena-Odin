#include "Components/Component.h"

namespace Engine
{
    // Una referencia miembro SOLO puede inicializarse en la lista de inicializacion (tras ":");
    // no se puede asignar dentro del cuerpo del constructor.
    Component::Component(Actor& InOwner)
        : Owner(InOwner)
    {
    }

    // Implementacion por defecto vacia (parametro sin nombre para evitar el aviso de "sin usar").
    void Component::Tick(float /*DeltaTime*/)
    {
    }

    Actor& Component::GetOwner() const
    {
        return Owner;
    }
}
