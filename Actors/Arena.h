#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

#include <array>
#include <cstddef>
#include <vector>

namespace Engine
{
    class Wall; //Solo guardo punteros a Wall, así que con declararla me basta y no incluyo su .h aquí.

    //[CAMBIO TANQUES] Actor propio: la arena del juego. No dibuja nada, solo tiene las paredes como hijas (es mi jerarquía de escena para el R9).
    //Root -> Arena -> WallTop, WallBottom, WallLeft, WallRight (bordes) y BlockCenter, BlockLeft, BlockRight (obstáculos).
    //Como las paredes son hijas, su posición es relativa a la Arena y si la moviera se moverían todas con ella. La idea la saqué del ejemplo de jerarquía del enunciado.
    //No se replica: el GameMode la crea igual en el servidor y en los clientes, y así las balas rebotan en el mismo sitio en todas las pantallas.
    //También hace las consultas de colisión con sus paredes, así el resto del código no tiene que conocer la lista de paredes.
    class Arena : public Actor
    {
    public:
        Arena();

        //Saca un círculo de las paredes que esté tocando y devuelve dónde tiene que quedar. Lo uso para que el tanque no atraviese paredes, tanto en el cliente como en el servidor.
        Vector2 ResolveCircle(const Vector2& Center, float Radius) const;

        //Si una bala toca una pared, la saca y le da la vuelta a la velocidad. Devuelve true si ha rebotado.
        //Las referencias "InOut" no son const porque la función las cambia; así no tengo que devolver dos cosas.
        bool BounceCircle(Vector2& InOutCenter, Vector2& InOutVelocity, float Radius) const;

        //Las cuatro esquinas donde pueden aparecer los tanques. Devuelvo const& porque es un miembro y no hace falta copiarlo.
        const std::array<Vector2, 4>& GetSpawnPoints() const;

        //Centro de la arena (hacia aquí miran los tanques al aparecer). Va por valor porque lo calculo, no lo tengo guardado.
        Vector2 GetCenter() const;

    private:
        void AddWall(std::string InName, const Vector2& InPosition, const Vector2& InSize);

        //Punteros que no son dueños: las paredes son hijas de la Arena y viven lo mismo que ella, así que nunca se quedan colgando.
        //Son const porque solo leo sus colliders, nunca cambio las paredes.
        std::vector<const Wall*> Walls;
        std::array<Vector2, 4> SpawnPoints;
    };
}
