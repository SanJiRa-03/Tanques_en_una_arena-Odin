#pragma once

#include "Components/Component.h"
#include "Core/Vector2.h" // Completo: guardamos un Vector2 POR VALOR (HalfSize).

#include <cstdint>

namespace Engine
{
    // Forma de colision. "enum class" (no un enum normal) para que sus valores no se mezclen
    // con otros nombres y no se conviertan solos a int.
    enum class ColliderShape : std::uint8_t
    {
        Circle,
        Box
    };

    // COMPONENTE PROPIO 1: "de que tamano y forma soy al chocar".
    //
    // El engine no expone el radio ni el tamano de las formas que dibuja (estan escondidos
    // dentro de sf::CircleShape / sf::RectangleShape), asi que los guardamos aqui. Lo llevan
    // los tanques (circulo), los proyectiles (circulo) y las paredes (caja).
    //
    // No declara Tick: es solo DATOS + consultas. Por eso HasCustomTick<ColliderComponent> es
    // false y el Actor no pierde tiempo recorriendolo cada frame.
    class ColliderComponent : public Component
    {
    public:
        // Dos constructores (sobrecarga): uno para circulos y otro para cajas. El compilador
        // elige cual usar segun el tipo del segundo argumento (float o Vector2).
        // Sin "explicit": ambos necesitan al menos 2 argumentos.
        ColliderComponent(Actor& InOwner, float InRadius);
        ColliderComponent(Actor& InOwner, const Vector2& InSize);

        // Getters "const": solo consultan. Los numeros pequenos se devuelven POR VALOR; el
        // Vector2 miembro, por referencia constante (ver Transform::GetPosition).
        ColliderShape GetShape() const;
        float GetRadius() const;
        const Vector2& GetHalfSize() const;

        // Centro en coordenadas de MUNDO (las formas se dibujan centradas en el actor).
        // Por valor: se CALCULA a partir de la jerarquia, no existe guardado.
        Vector2 GetCenter() const;

        // true si este collider toca a otro (circulo-circulo o circulo-caja).
        bool Overlaps(const ColliderComponent& Other) const;

    private:
        ColliderShape Shape;
        float Radius = 0.0f;
        Vector2 HalfSize;
    };
}
