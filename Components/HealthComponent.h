#pragma once

#include "Components/Component.h"

#include <cstdint>

namespace Engine
{
    // COMPONENTE PROPIO 2: la vida de un actor.
    //
    // En el SERVIDOR es la vida "de verdad": solo el servidor llama a ApplyDamage (autoridad).
    // En los CLIENTES es solo una copia para dibujar la barra: se rellena con SetHealth cuando
    // llega el mensaje HealthChanged. Un cliente nunca decide que alguien ha perdido vida.
    //
    // Separarlo en un componente permite reutilizarlo en cualquier actor (hoy solo los tanques,
    // pero podria tenerlo una torreta o un muro destructible) sin tocar su clase.
    class HealthComponent : public Component
    {
    public:
        HealthComponent(Actor& InOwner, std::uint8_t InMaxHealth);

        // Resta vida sin bajar de 0. Devuelve true si este golpe lo ha dejado a 0 (ha "caido").
        bool ApplyDamage(std::uint8_t Amount);

        // Vuelve a la vida maxima (al reaparecer).
        void ResetHealth();

        // Copia directa del valor (la usa el cliente al recibir HealthChanged).
        void SetHealth(std::uint8_t NewHealth);

        std::uint8_t GetHealth() const;
        std::uint8_t GetMaxHealth() const;
        bool IsDead() const;

        // 0.0 = sin vida, 1.0 = vida llena (para la barra de vida).
        float GetHealthRatio() const;

    private:
        std::uint8_t MaxHealth;
        std::uint8_t Health;
    };
}
