#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

#include <array>
#include <cstddef>
#include <vector>

namespace Engine
{
    class Wall;

    // ACTOR PROPIO: el escenario. Es un actor "contenedor" sin dibujo propio cuyas HIJAS son las
    // paredes (jerarquia de escena con sentido, requisito R9):
    //
    //   Root
    //    `- Arena
    //        |- WallTop, WallBottom, WallLeft, WallRight   (bordes)
    //        `- BlockCenter, BlockLeft, BlockRight          (obstaculos para rebotar)
    //
    // Como las paredes cuelgan de la Arena, su posicion es RELATIVA a ella: si movieramos la
    // Arena, se moverian todas juntas.
    //
    // No replicada: es identica en el servidor y en todos los clientes (la crea el GameMode en
    // las dos configuraciones), por eso las balas rebotan en el mismo sitio en todas partes.
    //
    // Ademas de ser el escenario, responde preguntas de colision sobre sus paredes. Asi nadie
    // mas necesita conocer la lista de paredes.
    class Arena : public Actor
    {
    public:
        Arena();

        // Saca un circulo de todas las paredes que toque y devuelve la posicion corregida.
        // Lo usa el PlayerController para que el tanque no atraviese paredes.
        Vector2 ResolveCircle(const Vector2& Center, float Radius) const;

        // Si un circulo en movimiento toca una pared, lo saca y refleja su velocidad (rebote).
        // Parametros "InOut": referencias NO const porque la funcion los MODIFICA.
        // Devuelve true si ha rebotado.
        bool BounceCircle(Vector2& InOutCenter, Vector2& InOutVelocity, float Radius) const;

        // Puntos de aparicion de los tanques (esquinas libres de la arena).
        const std::array<Vector2, 4>& GetSpawnPoints() const;

        // Centro de la arena (los tanques apuntan hacia aqui al aparecer).
        Vector2 GetCenter() const;

    private:
        void AddWall(std::string InName, const Vector2& InPosition, const Vector2& InSize);

        // Raw pointers NO propietarios: las paredes las POSEE la propia Arena como hijas
        // (Children). Viven exactamente lo mismo que la Arena: nunca quedan colgando.
        std::vector<const Wall*> Walls;
        std::array<Vector2, 4> SpawnPoints;
    };
}
