#include "Actors/Character.h"
#include "Components/CircleRenderComponent.h"

#include <algorithm> // std::min
namespace Engine
{
    Character::Character(std::string InName, float Radius, const sf::Color& Color)
        : Actor(std::move(InName))
    {
        AddComponent<CircleRenderComponent>(Radius, Color);
    }

    void Character::OnTick(float DeltaTime)
    {
        // Solo las COPIAS de jugadores ajenos se mueven solas. Los demas roles no hacen nada aqui.
        if (GetNetRole() != NetRole::SimulatedProxy)
        {
            return;
        }

        // La red nos da posiciones ~30 veces por segundo, pero dibujamos a 60 FPS: si saltaramos
        // de una posicion a otra el movimiento se veria a tirones. En su lugar nos acercamos a
        // la ultima posicion recibida un porcentaje en cada frame (interpolacion exponencial).
        // El min(1, ...) evita pasarse del objetivo si un frame dura mucho.
        constexpr float InterpolationSpeed = 15.0f;
        const float Alpha = std::min(1.0f, InterpolationSpeed * DeltaTime);

        const Vector2& Current = GetTransform().GetPosition();
        const Vector2 Target = GetReplicatedPosition();
        GetTransform().SetPosition(Current + (Target - Current) * Alpha);
    }
}
