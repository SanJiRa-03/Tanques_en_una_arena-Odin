#include "Components/HealthComponent.h"

#include <algorithm> //std::min

namespace Engine
{
    HealthComponent::HealthComponent(Actor& InOwner, std::uint8_t InMaxHealth)
        : Component(InOwner)
        , MaxHealth(InMaxHealth)
        , Health(InMaxHealth) //Se empieza con la vida llena.
    {
    }

    bool HealthComponent::ApplyDamage(std::uint8_t Amount)
    {
        if (Health == 0)
        {
            return false; //Si ya estaba caído hacemos que no pueda volver a morir.
        }

        //Restamos vida sin bajar de 0. Hacemos esto con std::min para evitar que Health sea negativo (un uint8_t que pasa de 0 da la vuelta a 255 --> desbordamiento).
        Health = static_cast<std::uint8_t>(Health - std::min(Health, Amount));
        return Health == 0; //Devuelvo si este golpe le ha dejado a 0, para que el GameMode empiece a contar su reaparición.
    }

    void HealthComponent::ResetHealth()
    {
        Health = MaxHealth;
    }

    void HealthComponent::SetHealth(std::uint8_t NewHealth)
    {
        //Nunca por encima del máximo, aunque llegue un valor raro por la red:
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
            return 0.0f; //Para no dividir entre 0: si la vida máxima fuera 0 devuelvo 0.0f.
        }

        return static_cast<float>(Health) / static_cast<float>(MaxHealth); //Paso a float antes de dividir, porque dividiendo enteros saldría 0 o 1.
    }
}
