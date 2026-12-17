#include "Components/ReplicatedMovementComponent.h"
#include "Core/Actor.h"

#include <algorithm> //std::min

namespace Engine
{
    ReplicatedMovementComponent::ReplicatedMovementComponent(Actor& InOwner, float InInterpolationSpeed)
        : Component(InOwner)
        , InterpolationSpeed(InInterpolationSpeed)
    {
    }

    void ReplicatedMovementComponent::Tick(float DeltaTime)
    {
        //Me guardo la referencia al dueño para no llamar a GetOwner() en cada línea.
        Actor& OwnerActor = GetOwner();

        //Solo se mueven solas las copias de actores de otros.
        if (OwnerActor.GetNetRole() != NetRole::SimulatedProxy)
        {
            return;
        }

        //Alpha es el trozo del camino que recorro este frame. Depende de DeltaTime, así va igual a 30 que a 144 FPS. Con std::min(1, ...) no me paso si un frame dura mucho.
        const float Alpha = std::min(1.0f, InterpolationSpeed * DeltaTime);

        //Copia y no referencia, porque la voy a cambiar justo después.
        const Vector2 Current = OwnerActor.GetTransform().GetPosition();
        const Vector2& Target = OwnerActor.GetReplicatedPosition(); //La última posición que llegó por WorldState (la guarda el NetDriver).
        OwnerActor.GetTransform().SetPosition(Current + (Target - Current) * Alpha);
    }
}
