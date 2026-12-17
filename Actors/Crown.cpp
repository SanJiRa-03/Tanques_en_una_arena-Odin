#include "Actors/Crown.h"
#include "Components/RectangleRenderComponent.h"

namespace Engine
{
    namespace
    {
        constexpr float CrownSize = 16.0f;
        constexpr float CrownGap = 28.0f;      // por encima de la barra de vida
        constexpr float CrownRotation = 45.0f; // un cuadrado girado 45 grados = un rombo

        const sf::Color CrownColor(255, 215, 0); // dorado
    }

    Crown::Crown(float InTankRadius)
        : Actor("Crown")
    {
        GetTransform().SetPosition({ 0.0f, -(InTankRadius + CrownGap) });
        GetTransform().SetRotation(CrownRotation);
        AddComponent<RectangleRenderComponent>(CrownSize, CrownColor);
    }
}
