#pragma once

#include "Core/Vector2.h"

namespace Engine
{
    //[CAMBIO TANQUES] El engine no trae colisiones, así que las hice yo. Están todas aquí juntas, como pide el apartado 4.2 del enunciado, y las usan el ColliderComponent, la Arena y el GameMode.
    //Son funciones sueltas porque no guardan nada: reciben datos y devuelven un resultado, así que no hacía falta meterlas en una clase.
    //Las cajas se describen por su centro y su medio tamaño (HalfSize): una pared de 200x20 tiene HalfSize = (100, 10).
    //Usé el centro porque RectangleRenderComponent también dibuja centrado en el actor, y así el dibujo y la colisión coinciden.

    //true si dos círculos se tocan (distancia entre centros <= suma de radios). Comparo al cuadrado con DistanceSquared para no hacer la raíz.
    bool CirclesOverlap(const Vector2& CenterA, float RadiusA, const Vector2& CenterB, float RadiusB);

    //El punto de la caja más cercano a "Point" (si Point está dentro, devuelve el mismo Point).
    Vector2 ClosestPointOnBox(const Vector2& Point, const Vector2& BoxCenter, const Vector2& BoxHalfSize);

    //true si un círculo toca una caja. Es como el CircleOverlapsSquare del enunciado pero con HalfSize, porque mis paredes no son cuadradas.
    bool CircleOverlapsBox(const Vector2& CircleCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize);

    //Si el círculo toca la caja, lo empuja fuera (corrige InOutCenter) y devuelve en OutNormal hacia dónde lo ha empujado (la normal de la cara que ha tocado).
    //Devuelve false (y no toca nada) si no ha habido choque.
    //Lo usan los tanques para no atravesar paredes y las balas para rebotar; por eso devuelve la normal aunque el tanque no la use.
    bool PushCircleOutOfBox(Vector2& InOutCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize, Vector2& OutNormal);

    //Fórmula del rebote: V' = V - 2 * (V . N) * N, con N unitaria. Es como una bola de billar: solo cambia de sentido la parte que va contra la pared.
    Vector2 Reflect(const Vector2& Velocity, const Vector2& Normal);
}
