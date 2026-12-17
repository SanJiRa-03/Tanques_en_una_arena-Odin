#include "Components/ReplicatedMovementComponent.h"
#include "Core/Actor.h"

#include <algorithm> // std::min

namespace Engine
{
    ReplicatedMovementComponent::ReplicatedMovementComponent(Actor& InOwner, float InInterpolationSpeed)
        : Component(InOwner)
        , InterpolationSpeed(InInterpolationSpeed)
    {
    }

    void ReplicatedMovementComponent::Tick(float DeltaTime)
    {
        Actor& OwnerActor = GetOwner();

        // Solo las copias de actores ajenos se mueven solas.
        if (OwnerActor.GetNetRole() != NetRole::SimulatedProxy)
        {
            return;
        }

        // Alpha = que porcentaje del camino recorremos este frame. Depende de DeltaTime, asi que
        // va igual de rapido a 30 que a 144 FPS. El min(1, ...) evita pasarse si un frame es largo.
        const float Alpha = std::min(1.0f, InterpolationSpeed * DeltaTime);

        // Copia (no referencia) de la posicion actual: la vamos a sobrescribir justo despues.
        const Vector2 Current = OwnerActor.GetTransform().GetPosition();
        const Vector2& Target = OwnerActor.GetReplicatedPosition();
        OwnerActor.GetTransform().SetPosition(Current + (Target - Current) * Alpha);
    }
}
