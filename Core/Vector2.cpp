#include "Core/Vector2.h"

#include <cmath> // std::sqrt

namespace Engine
{
    // "Vector2::" indica que estamos definiendo un metodo de la clase Vector2.
    Vector2& Vector2::operator+=(const Vector2& Other)
    {
        X += Other.X;
        Y += Other.Y;
        // "this" es un puntero al objeto actual; "*this" es el objeto en si. Devolverlo
        // permite encadenar operaciones (a += b += c).
        return *this;
    }

    Vector2& Vector2::operator-=(const Vector2& Other)
    {
        X -= Other.X;
        Y -= Other.Y;
        return *this;
    }

    Vector2& Vector2::operator*=(float Scalar)
    {
        X *= Scalar;
        Y *= Scalar;
        return *this;
    }

    Vector2& Vector2::operator/=(float Scalar)
    {
        X /= Scalar;
        Y /= Scalar;
        return *this;
    }

    float Vector2::Dot(const Vector2& Other) const
    {
        return X * Other.X + Y * Other.Y;
    }

    float Vector2::Cross(const Vector2& Other) const
    {
        return X * Other.Y - Y * Other.X;
    }

    float Vector2::LengthSquared() const
    {
        // El producto escalar de un vector consigo mismo es su longitud al cuadrado.
        return Dot(*this);
    }

    float Vector2::Length() const
    {
        return std::sqrt(LengthSquared());
    }

    Vector2 Vector2::Normalized() const
    {
        const float VectorLength = Length();
        // Dividir entre 0 daria NaN (valor invalido); lo evitamos devolviendo el vector cero.
        if (VectorLength == 0.0f)
        {
            // Las llaves construyen un Vector2 directamente (inicializacion de agregado).
            return { 0.0f, 0.0f };
        }

        return { X / VectorLength, Y / VectorLength };
    }

    // Los operadores libres se escriben a partir de los compuestos para no repetir logica.
    Vector2 operator+(Vector2 Lhs, const Vector2& Rhs)
    {
        // Lhs es una COPIA (va por valor): modificarla no afecta al vector original del llamador.
        Lhs += Rhs;
        return Lhs;
    }

    Vector2 operator-(Vector2 Lhs, const Vector2& Rhs)
    {
        Lhs -= Rhs;
        return Lhs;
    }

    Vector2 operator-(const Vector2& InVector)
    {
        return { -InVector.X, -InVector.Y };
    }

    Vector2 operator*(Vector2 InVector, float Scalar)
    {
        InVector *= Scalar;
        return InVector;
    }

    Vector2 operator*(float Scalar, Vector2 InVector)
    {
        InVector *= Scalar;
        return InVector;
    }

    Vector2 operator/(Vector2 InVector, float Scalar)
    {
        InVector /= Scalar;
        return InVector;
    }

    bool operator==(const Vector2& Lhs, const Vector2& Rhs)
    {
        return Lhs.X == Rhs.X && Lhs.Y == Rhs.Y;
    }

    bool operator!=(const Vector2& Lhs, const Vector2& Rhs)
    {
        // Reutilizamos == para que ambos operadores siempre sean coherentes.
        return !(Lhs == Rhs);
    }

    float DistanceSquared(const Vector2& A, const Vector2& B)
    {
        return (B - A).LengthSquared();
    }

    float Distance(const Vector2& A, const Vector2& B)
    {
        return (B - A).Length();
    }

    bool NearlyEqual(const Vector2& A, const Vector2& B, float Epsilon)
    {
        // Comparar distancias al cuadrado evita calcular la raiz cuadrada (mas costosa).
        return DistanceSquared(A, B) <= Epsilon * Epsilon;
    }
}
