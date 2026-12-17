#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

namespace Engine
{
    // ACTOR PROPIO: el canon del tanque. Es HIJO del tanque (jerarquia, R9): su posicion es
    // RELATIVA al tanque, asi que cuando el tanque se mueve el canon le sigue solo, sin codigo.
    //
    // Solo es visual (no replicado): cada maquina lo orienta segun la direccion de apuntado
    // que conoce del tanque (ver Tank::SetAimDirection).
    class TankTurret : public Actor
    {
    public:
        // "explicit": constructor que se puede llamar con UN solo argumento.
        explicit TankTurret(float InTankRadius);

        // Coloca el canon en el borde del tanque, mirando hacia Direction (unitaria).
        void PointAt(const Vector2& Direction);

    private:
        float TankRadius;
    };
}
