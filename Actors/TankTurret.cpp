#include "Actors/TankTurret.h"
#include "Components/RectangleRenderComponent.h"

#include <cmath> //std::atan2

namespace Engine
{
    namespace
    {
        constexpr float TurretLength = 26.0f;
        constexpr float TurretWidth = 9.0f;
        constexpr float RadiansToDegrees = 57.2957795f; //180 / pi, para pasar de radianes a grados.

        //El centro del cañón va al 80% del radio, así sale medio cañón fuera del círculo.
        constexpr float TurretOffsetFactor = 0.8f;

        const sf::Color TurretColor(40, 40, 40);
    }

    TankTurret::TankTurret(float InTankRadius)
        : Actor("Turret")
        , TankRadius(InTankRadius)
    {
        //Rectángulo alargado en X. Girándolo apunta hacia donde quiera.
        AddComponent<RectangleRenderComponent>(Vector2{ TurretLength, TurretWidth }, TurretColor);
        PointAt(Vector2{ 1.0f, 0.0f }); //Empieza mirando a la derecha hasta que el tanque le diga otra cosa.
    }

    void TankTurret::PointAt(const Vector2& Direction)
    {
        //Posición relativa al tanque: un poco hacia fuera en la dirección en la que apunto.
        GetTransform().SetPosition(Direction * (TankRadius * TurretOffsetFactor));

        //std::atan2 me da el ángulo en radianes y el Transform de Odin lo quiere en grados.
        GetTransform().SetRotation(std::atan2(Direction.Y, Direction.X) * RadiansToDegrees);
    }
}
