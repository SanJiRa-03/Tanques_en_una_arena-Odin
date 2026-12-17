#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

namespace Engine
{
    //[CAMBIO TANQUES] Actor propio: el cañón del tanque. Es hijo del tanque (R9), así que va donde va el tanque sin hacer nada.
    //Solo es visual y no se replica: cada máquina lo gira según la dirección que conoce del tanque (ver Tank::SetAimDirection).
    class TankTurret : public Actor
    {
    public:
        //explicit porque se puede llamar con un solo argumento.
        explicit TankTurret(float InTankRadius);

        //Pone el cañón en el borde del tanque mirando hacia Direction (tiene que ser unitaria).
        void PointAt(const Vector2& Direction);

    private:
        float TankRadius; //Lo guardo por valor porque es un float y lo uso cada vez que el cañón gira.
    };
}
