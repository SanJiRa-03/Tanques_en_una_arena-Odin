#include "Core/Collision.h"

#include <algorithm> //std::clamp
#include <cmath> //std::abs

namespace Engine
{
    namespace
    {
        //Margen para dejar el círculo justo fuera de la pared al empujarlo. Si lo dejara en el borde exacto, el frame siguiente volvería a contar como choque.
        constexpr float SeparationEpsilon = 0.01f;
    }

    //La misma cuenta que viene en el enunciado: comparo las distancias al cuadrado para no hacer la raíz.
    bool CirclesOverlap(const Vector2& CenterA, float RadiusA, const Vector2& CenterB, float RadiusB)
    {
        const float RadiusSum = RadiusA + RadiusB;
        return DistanceSquared(CenterA, CenterB) <= RadiusSum * RadiusSum;
    }

    Vector2 ClosestPointOnBox(const Vector2& Point, const Vector2& BoxCenter, const Vector2& BoxHalfSize)
    {
        //std::clamp mete cada coordenada entre los bordes de la caja.
        return Vector2{
            std::clamp(Point.X, BoxCenter.X - BoxHalfSize.X, BoxCenter.X + BoxHalfSize.X),
            std::clamp(Point.Y, BoxCenter.Y - BoxHalfSize.Y, BoxCenter.Y + BoxHalfSize.Y) };
    }

    bool CircleOverlapsBox(const Vector2& CircleCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize)
    {
        //Si el punto de la caja más cercano está a menos de un radio, se tocan.
        const Vector2 Closest = ClosestPointOnBox(CircleCenter, BoxCenter, BoxHalfSize);
        return DistanceSquared(CircleCenter, Closest) <= Radius * Radius;
    }

    bool PushCircleOutOfBox(Vector2& InOutCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize, Vector2& OutNormal)
    {
        //Parte de la misma idea que CircleOverlapsBox, pero además corrige la posición, que es lo que hace falta para una pared sólida.
        const Vector2 Closest = ClosestPointOnBox(InOutCenter, BoxCenter, BoxHalfSize);
        const Vector2 FromBoxToCircle = InOutCenter - Closest;
        const float DistanceSq = FromBoxToCircle.LengthSquared();

        if (DistanceSq > Radius * Radius)
        {
            return false; //No se tocan.
        }

        if (DistanceSq > 0.0f)
        {
            //Caso normal: el centro está fuera de la caja. La normal va del punto más cercano al centro del círculo, y lo dejo a "Radius" de distancia.
            OutNormal = FromBoxToCircle.Normalized();
            InOutCenter = Closest + OutNormal * (Radius + SeparationEpsilon);
            return true;
        }

        //Caso raro. El centro se ha metido dentro de la caja (por ejemplo, un frame muy largo).
        //A continuación, nos toca sacarlo por la cara con menos penetración, que es por donde probablemente entró.
        const Vector2 Offset = InOutCenter - BoxCenter;
        const float PenetrationX = BoxHalfSize.X - std::abs(Offset.X);
        const float PenetrationY = BoxHalfSize.Y - std::abs(Offset.Y);

        //Side es -1 o 1 según el lado de la caja en el que está el centro, para empujarlo hacia ese lado.
        if (PenetrationX < PenetrationY)
        {
            const float Side = (Offset.X < 0.0f) ? -1.0f : 1.0f;
            OutNormal = Vector2{ Side, 0.0f };
            InOutCenter.X = BoxCenter.X + Side * (BoxHalfSize.X + Radius + SeparationEpsilon);
        }
        else
        {
            const float Side = (Offset.Y < 0.0f) ? -1.0f : 1.0f;
            OutNormal = Vector2{ 0.0f, Side };
            InOutCenter.Y = BoxCenter.Y + Side * (BoxHalfSize.Y + Radius + SeparationEpsilon);
        }

        return true;
    }

    Vector2 Reflect(const Vector2& Velocity, const Vector2& Normal)
    {
        //Velocity.Dot(Normal) es la parte de la velocidad que va contra la pared. Al restarla dos veces cambia de sentido y lo demás se queda igual.
        return Velocity - Normal * (2.0f * Velocity.Dot(Normal));
    }
}