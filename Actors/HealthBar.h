#pragma once

#include "Core/Actor.h"

namespace Engine
{
    class RectangleRenderComponent;

    //[CAMBIO TANQUES] Actor propio: la barra de vida que va encima del tanque. Es hija del tanque (R9), así que le sigue sola.
    //Solo es visual. No pregunta nada cada frame: el Tank le dice cuánta vida enseñar cuando cambia, por eso no necesita OnTick.
    class HealthBar : public Actor
    {
    public:
        explicit HealthBar(float InTankRadius);

        //Ratio va de 0.0 (vacía) a 1.0 (llena). Cambia el ancho y el color.
        void SetRatio(float Ratio);

    private:
        //Puntero a mi propio componente; el dueño es el vector Components del Actor.
        RectangleRenderComponent* Bar = nullptr;
    };
}
