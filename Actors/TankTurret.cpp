#include "Actors/TankTurret.h"
#include "Components/RectangleRenderComponent.h"

#include <cmath> // std::atan2

namespace Engine
{
    namespace
    {
        constexpr float TurretLength = 26.0f;
        constexpr float TurretWidth = 9.0f;
        constexpr float RadiansToDegrees = 57.2957795f; // 180 / pi

        // El centro del canon queda al 80% del radio: asi la mitad del canon "sale" del circulo.
        constexpr float TurretOffsetFactor = 0.8f;

        const sf::Color TurretColor(40, 40, 40);
    }

    TankTurret::TankTurret(float InTankRadius)
        : Actor("Turret")
        , TankRadius(InTankRadius)
    {
        // Rectangulo alargado: largo en X, estrecho en Y. Al rotarlo, apunta hacia donde queramos.
        AddComponent<RectangleRenderComponent>(Vector2{ TurretLength, TurretWidth }, TurretColor);
        PointAt(Vector2{ 1.0f, 0.0f });
    }

    void TankTurret::PointAt(const Vector2& Direction)
    {
        // Posicion RELATIVA al tanque (es su hijo).
        GetTransform().SetPosition(Direction * (TankRadius * TurretOffsetFactor));

        // atan2 da el angulo (en radianes) de la direccion; SFML lo quiere en grados.
        GetTransform().SetRotation(std::atan2(Direction.Y, Direction.X) * RadiansToDegrees);
    }
}
