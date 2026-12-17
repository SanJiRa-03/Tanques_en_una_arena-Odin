#pragma once

#include "Components/Component.h"

#include <cstdint>

namespace Engine
{
    //[CAMBIO TANQUES] Componente propio: la vida de un actor.
    //En el servidor es la vida de verdad, y solo el servidor llama a ApplyDamage porque es quien manda.
    //En los clientes es una copia para pintar la barra; se rellena con SetHealth al llegar HealthChanged. Un cliente nunca decide que alguien pierde vida.
    //Lo hice componente para poder ponérselo a cualquier actor sin tocar su clase (ahora solo lo usan los tanques).
    //Es un std::uint8_t porque la vida nunca pasa de 3 y así ocupa 1 byte al mandarla por red.
    class HealthComponent : public Component
    {
    public:
        HealthComponent(Actor& InOwner, std::uint8_t InMaxHealth);

        //Quita vida sin bajar de 0. Devuelve true si este golpe le ha dejado a 0.
        bool ApplyDamage(std::uint8_t Amount);

        //Vuelve a la vida máxima (al reaparecer).
        void ResetHealth();

        //Pone el valor tal cual (lo usa el cliente al recibir HealthChanged).
        void SetHealth(std::uint8_t NewHealth);

        std::uint8_t GetHealth() const;
        std::uint8_t GetMaxHealth() const;
        bool IsDead() const;

        //0.0 = sin vida, 1.0 = vida llena (para la barra).
        float GetHealthRatio() const;

    private:
        std::uint8_t MaxHealth;
        std::uint8_t Health;
    };
}
