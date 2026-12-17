#include "Core/Collision.h"

#include <algorithm> // std::clamp
#include <cmath>     // std::abs

namespace Engine
{
    namespace
    {
        // Margen minimo para dejar al circulo justo FUERA de la pared tras empujarlo (si lo
        // dejaramos exactamente en el borde, el siguiente frame volveria a contar como choque).
        constexpr float SeparationEpsilon = 0.01f;
    }

    bool CirclesOverlap(const Vector2& CenterA, float RadiusA, const Vector2& CenterB, float RadiusB)
    {
        const float RadiusSum = RadiusA + RadiusB;
        return DistanceSquared(CenterA, CenterB) <= RadiusSum * RadiusSum;
    }

    Vector2 ClosestPointOnBox(const Vector2& Point, const Vector2& BoxCenter, const Vector2& BoxHalfSize)
    {
        // clamp "encierra" cada coordenada entre el borde izquierdo/derecho (o superior/inferior).
        return Vector2{
            std::clamp(Point.X, BoxCenter.X - BoxHalfSize.X, BoxCenter.X + BoxHalfSize.X),
            std::clamp(Point.Y, BoxCenter.Y - BoxHalfSize.Y, BoxCenter.Y + BoxHalfSize.Y) };
    }

    bool CircleOverlapsBox(const Vector2& CircleCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize)
    {
        const Vector2 Closest = ClosestPointOnBox(CircleCenter, BoxCenter, BoxHalfSize);
        return DistanceSquared(CircleCenter, Closest) <= Radius * Radius;
    }

    bool PushCircleOutOfBox(Vector2& InOutCenter, float Radius, const Vector2& BoxCenter, const Vector2& BoxHalfSize, Vector2& OutNormal)
    {
        const Vector2 Closest = ClosestPointOnBox(InOutCenter, BoxCenter, BoxHalfSize);
        const Vector2 FromBoxToCircle = InOutCenter - Closest;
        const float DistanceSq = FromBoxToCircle.LengthSquared();

        if (DistanceSq > Radius * Radius)
        {
            return false; // No se tocan.
        }

        if (DistanceSq > 0.0f)
        {
            // Caso normal: el centro esta FUERA de la caja. La normal apunta del punto mas
            // cercano hacia el centro del circulo, y lo dejamos a "Radius" de distancia.
            OutNormal = FromBoxToCircle.Normalized();
            InOutCenter = Closest + OutNormal * (Radius + SeparationEpsilon);
            return true;
        }

        // Caso raro: el centro se ha metido DENTRO de la caja (por ejemplo, un frame muy largo).
        // Lo sacamos por la cara con MENOS penetracion, que es por donde probablemente entro.
        const Vector2 Offset = InOutCenter - BoxCenter;
        const float PenetrationX = BoxHalfSize.X - std::abs(Offset.X);
        const float PenetrationY = BoxHalfSize.Y - std::abs(Offset.Y);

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
        return Velocity - Normal * (2.0f * Velocity.Dot(Normal));
    }
}
