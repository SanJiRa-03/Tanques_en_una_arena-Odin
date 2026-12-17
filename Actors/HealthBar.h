#pragma once

#include "Core/Actor.h"

namespace Engine
{
    class RectangleRenderComponent;

    // ACTOR PROPIO: barra de vida flotando encima del tanque. Es HIJO del tanque (R9), asi que
    // le sigue a todas partes sin codigo extra.
    //
    // Solo visual. No consulta nada por si misma: el Tank le dice cuanta vida mostrar (SetRatio) cada
    // vez que cambia, en vez de consultarlo cada frame (no necesita OnTick).
    class HealthBar : public Actor
    {
    public:
        explicit HealthBar(float InTankRadius);

        // Ratio = 0.0 (vacia) ... 1.0 (llena). Cambia el ancho y el color (verde -> rojo).
        void SetRatio(float Ratio);

    private:
        // Raw pointer NO propietario a nuestro propio componente (lo posee Components).
        RectangleRenderComponent* Bar = nullptr;
    };
}
