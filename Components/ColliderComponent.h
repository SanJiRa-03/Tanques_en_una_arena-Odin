#pragma once

#include "Components/Component.h"
#include "Core/Vector2.h" //Lo incluyo entero porque HalfSize es un Vector2 guardado por valor.

#include <cstdint>

namespace Engine
{
    //Forma de colisión. "enum class" (no un enum normal) para que sus valores no se mezclen con otros nombres y no se conviertan solos a int.
    enum class ColliderShape : std::uint8_t
    {
        Circle,
        Box
    };

    //[CAMBIO TANQUES] Componente propio: el tamaño y la forma de un actor para chocar.
    //El engine no deja leer el radio ni el tamaño de las formas que dibuja (están dentro de sf::CircleShape / sf::RectangleShape), así que los guardo aquí, como sugiere el enunciado en el apartado 4.2.
    //Lo llevan los tanques y las balas (círculo) y las paredes (caja).
    //No tiene Tick porque solo guarda datos y responde preguntas, así HasCustomTick<ColliderComponent> es false y no se recorre cada frame.
    class ColliderComponent : public Component
    {
    public:
        //Dos constructores: uno para círculos y otro para cajas. El compilador elige uno según si le paso un float o un Vector2.
        //No llevan explicit porque los dos tienen al menos 2 argumentos.
        ColliderComponent(Actor& InOwner, float InRadius);
        ColliderComponent(Actor& InOwner, const Vector2& InSize);

        //Getters const porque solo consultan. Los números van por valor y el Vector2 por referencia const, como Transform::GetPosition.
        ColliderShape GetShape() const;
        float GetRadius() const;
        const Vector2& GetHalfSize() const;

        //Centro en coordenadas de mundo. Va por valor porque se calcula con la jerarquía, no está guardado.
        Vector2 GetCenter() const;

        //Vale true si este collider toca a otro (puede ser círculo con círculo o círculo con caja).
        bool Overlaps(const ColliderComponent& Other) const;

    private:
        ColliderShape Shape;
        float Radius = 0.0f;
        Vector2 HalfSize;
    };
}
