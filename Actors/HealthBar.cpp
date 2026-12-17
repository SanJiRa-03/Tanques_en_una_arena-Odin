#include "Actors/HealthBar.h"
#include "Components/RectangleRenderComponent.h"

namespace Engine
{
    namespace
    {
        constexpr float BarWidth = 44.0f;
        constexpr float BarHeight = 6.0f;
        constexpr float BarGap = 10.0f; // separacion entre el tanque y la barra

        // Por encima de 2/3 de vida la barra es verde; por encima de 1/3, amarilla; si no, roja.
        constexpr float HighHealthRatio = 0.67f;
        constexpr float LowHealthRatio = 0.34f;

        const sf::Color FullColor(60, 220, 60);
        const sf::Color HalfColor(240, 200, 40);
        const sf::Color LowColor(230, 50, 50);
    }

    HealthBar::HealthBar(float InTankRadius)
        : Actor("HealthBar")
    {
        // Encima del tanque (Y negativa = hacia arriba). Posicion RELATIVA al padre.
        GetTransform().SetPosition({ 0.0f, -(InTankRadius + BarGap) });
        Bar = &AddComponent<RectangleRenderComponent>(Vector2{ BarWidth, BarHeight }, FullColor);
    }

    void HealthBar::SetRatio(float Ratio)
    {
        // La barra encoge desde los dos lados (se dibuja centrada).
        Bar->SetSize({ BarWidth * Ratio, BarHeight });

        if (Ratio > HighHealthRatio)
        {
            Bar->SetFillColor(FullColor);
        }
        else if (Ratio > LowHealthRatio)
        {
            Bar->SetFillColor(HalfColor);
        }
        else
        {
            Bar->SetFillColor(LowColor);
        }
    }
}
