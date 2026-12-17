#pragma once

#include "Components/Component.h"

namespace Engine
{
    //[CAMBIO TANQUES] Componente propio con Tick: suaviza el movimiento de las balas en los clientes.
    //Las posiciones llegan unas 30 veces por segundo pero dibujamos a 60 FPS, así que si saltara de una a otra la bala iría a tirones.
    //Lo que hago es acercar la bala un poco cada frame a la última posición recibida (interpolación exponencial).
    //La cuenta la saqué de Character::OnTick del proyecto base, que solo valía para personajes. El enunciado dice que los actores replicados que se mueven también hay que suavizarlos y que es buena idea hacerlo en un componente, así que lo hice aquí.
    //Solo hace algo si el dueño es SimulatedProxy; en el servidor no hace nada.
    class ReplicatedMovementComponent : public Component
    {
    public:
        //Cuanto más alto, antes llega a la posición recibida (y menos suave se ve).
        ReplicatedMovementComponent(Actor& InOwner, float InInterpolationSpeed);

        //Al tener Tick, HasCustomTick<ReplicatedMovementComponent> es true y el Actor lo llama cada frame.
        void Tick(float DeltaTime) override;

    private:
        float InterpolationSpeed;
    };
}
