#pragma once

#include "Components/Component.h"

namespace Engine
{
    // COMPONENTE PROPIO 3 (con Tick): suaviza el movimiento de las COPIAS remotas.
    //
    // La red nos da posiciones ~30 veces por segundo (WorldState), pero dibujamos a 60 FPS. Si
    // saltaramos de una posicion a la siguiente, el movimiento se veria a tirones. Este
    // componente acerca el actor a la ultima posicion recibida un poco cada frame
    // (interpolacion exponencial).
    //
    // Antes esta logica estaba escrita a mano dentro de Character::OnTick. Al sacarla a un
    // componente la REUTILIZAN los tanques y los proyectiles (cada uno con su velocidad).
    //
    // Solo actua si el dueno es SimulatedProxy: en el servidor (Authority) y en mi propio
    // tanque (AutonomousProxy) no hace nada.
    class ReplicatedMovementComponent : public Component
    {
    public:
        // InterpolationSpeed: cuanto mas alto, antes alcanza la posicion recibida (y menos suave).
        ReplicatedMovementComponent(Actor& InOwner, float InInterpolationSpeed);

        // Declarar Tick hace que HasCustomTick<ReplicatedMovementComponent> sea true: el Actor
        // lo apunta en TickableComponents y lo recorre cada frame.
        void Tick(float DeltaTime) override;

    private:
        float InterpolationSpeed;
    };
}
