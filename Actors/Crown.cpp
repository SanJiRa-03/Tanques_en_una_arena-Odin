#include "Actors/Crown.h"
#include "Components/RectangleRenderComponent.h"

namespace Engine
{
    namespace
    {
        constexpr float CrownSize = 16.0f;
        constexpr float CrownGap = 28.0f; //Distancia sobre el tanque, para que quede por encima de la barra de vida.
        constexpr float CrownRotation = 45.0f; //Un cuadrado girado 45 grados es un rombo, y ese rombo es la corona.

        const sf::Color CrownColor(255, 215, 0); //Dorado.
    }

    Crown::Crown(float InTankRadius)
        : Actor("Crown")
    {
        //Posición relativa al tanque, que es su padre. La Y negativa es hacia arriba porque en pantalla la Y crece hacia abajo.
        GetTransform().SetPosition({ 0.0f, -(InTankRadius + CrownGap) });
        GetTransform().SetRotation(CrownRotation);

        //No hice un dibujo especial para la corona, me vale con el RectangleRenderComponent girado.
        AddComponent<RectangleRenderComponent>(CrownSize, CrownColor);
    }
}
