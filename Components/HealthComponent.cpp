#include "Components/HealthComponent.h"

#include <algorithm> // std::min

namespace Engine
{
    HealthComponent::HealthComponent(Actor& InOwner, std::uint8_t InMaxHealth)
        : Component(InOwner)
        , MaxHealth(InMaxHealth)
        , Health(InMaxHealth) // Se empieza con la vida llena.
    {
    }

    bool HealthComponent::ApplyDamage(std::uint8_t Amount)
    {
        if (Health == 0)
        {
            return false; // Ya estaba caido: no puede "volver a morir".
        }

        // Sin bajar de 0: un uint8_t que pasa de 0 da la vuelta a 255 (desbordamiento).
        Health = static_cast<std::uint8_t>(Health - std::min(Health, Amount));
        return Health == 0;
    }

    void HealthComponent::ResetHealth()
    {
        Health = MaxHealth;
    }

    void HealthComponent::SetHealth(std::uint8_t NewHealth)
    {
        // Nunca por encima del maximo, aunque llegue un valor raro por la red.
        Health = std::min(NewHealth, MaxHealth);
    }

    std::uint8_t HealthComponent::GetHealth() const
    {
        return Health;
    }

    std::uint8_t HealthComponent::GetMaxHealth() const
    {
        return MaxHealth;
    }

    bool HealthComponent::IsDead() const
    {
        return Health == 0;
    }

    float HealthComponent::GetHealthRatio() const
    {
        if (MaxHealth == 0)
        {
            return 0.0f; // Evita dividir entre 0.
        }

        return static_cast<float>(Health) / static_cast<float>(MaxHealth);
    }
}
