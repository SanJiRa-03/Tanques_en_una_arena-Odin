#include "Core/Transform.h"

namespace Engine
{
    // Lista de inicializacion (tras los ":"): construye cada miembro DIRECTAMENTE con su valor.
    // Es mejor que asignar dentro del cuerpo { }, que primero construiria el miembro con su valor
    // por defecto y luego lo sobrescribiria. Los miembros se inicializan en el orden en que
    // estan DECLARADOS en la clase, no en el orden de esta lista.
    Transform::Transform(const Vector2& InPosition, float InRotationDegrees, const Vector2& InScale)
        : Position(InPosition)
        , RotationDegrees(InRotationDegrees)
        , Scale(InScale)
    {
    }

    const Vector2& Transform::GetPosition() const
    {
        return Position;
    }

    void Transform::SetPosition(const Vector2& NewPosition)
    {
        Position = NewPosition; // Copia el valor (Vector2 es un tipo valor).
    }

    void Transform::Translate(const Vector2& Delta)
    {
        Position += Delta; // Usa el operator+= que definimos en Vector2.
    }

    float Transform::GetRotation() const
    {
        return RotationDegrees;
    }

    void Transform::SetRotation(float Degrees)
    {
        RotationDegrees = Degrees;
    }

    void Transform::Rotate(float DeltaDegrees)
    {
        RotationDegrees += DeltaDegrees;
    }

    const Vector2& Transform::GetScale() const
    {
        return Scale;
    }

    void Transform::SetScale(const Vector2& NewScale)
    {
        Scale = NewScale;
    }
}
