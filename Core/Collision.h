#pragma once

#include "Core/Vector2.h"

namespace Engine
{
    // =========================================================================================
    //  FUNCIONES DE COLISION (2D, sin rotacion)
    //
    //  El engine no trae colisiones, asi que las calculamos nosotros. Estan TODAS aqui, en un
    //  unico sitio, y las reutilizan el ColliderComponent, la Arena y el GameMode.
    //  Son funciones libres (no metodos) porque no necesitan guardar estado: reciben datos y
    //  devuelven un resultado.
    //
    //  Las cajas se describen por su CENTRO y su MEDIO TAMANO (HalfSize): una pared de 200x20
    //  tiene HalfSize = (100, 10). Asi las cuentas salen mas cortas.
    // =========================================================================================

    // true si dos circulos se tocan: distancia entre centros <= suma de radios.
    // Se compara al cuadrado (DistanceSquared) para no calcular la raiz cuadrada.
    bool CirclesOverlap(const Vector2& CenterA, float RadiusA, const Vector2& CenterB, float RadiusB);

    // Punto de la caja mas cercano a "Point" (si Point esta dentro, devuelve el propio Point).
    Vector2 ClosestPointOnBox(const Vector2& Point, const Vector2& BoxCenter, const Vector2& BoxHalfSize);

    // true si un circulo toca una caja.
    bool CircleOverlapsBox(const Vector2& CircleCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize);

    // Si el circulo se mete en la caja, lo SACA (corrige InOutCenter) y devuelve en OutNormal la
    // direccion unitaria hacia la que se ha empujado (la "normal" de la cara tocada).
    // Devuelve false (y no toca nada) si no habia choque.
    // Lo usan los tanques (para no atravesar paredes) y los proyectiles (para rebotar).
    bool PushCircleOutOfBox(Vector2& InOutCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize, Vector2& OutNormal);

    // Rebote: refleja la velocidad respecto a la normal de la pared (como una bola de billar).
    // Formula: V' = V - 2 * (V . N) * N   (N unitaria).
    Vector2 Reflect(const Vector2& Velocity, const Vector2& Normal);
}
