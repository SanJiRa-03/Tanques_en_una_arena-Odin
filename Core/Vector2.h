// Evita que el compilador procese este fichero mas de una vez en la misma unidad de
// compilacion (si dos .h lo incluyen, sin esto daria errores de "redefinicion").
#pragma once

// Todo el motor vive en el namespace Engine para no chocar con nombres de otras librerias
// (p.ej. SFML tiene su propio sf::Vector2f).
namespace Engine
{
    // Vector 2D simple usado para posiciones, direcciones y escalas.
    //
    // "struct" = "class" pero con miembros publicos por defecto: se usa para datos simples sin
    // nada que proteger. Al no declarar constructores es un "agregado": se crea con llaves,
    // p.ej. Vector2{ 1.0f, 2.0f } (si anadieramos un constructor, dejaria de serlo).
    // Tampoco declara destructor ni copia: los que genera el compilador ya son correctos
    // (es un tipo "valor": se copia sin problemas, y nadie hereda de el, asi que no es virtual).
    struct Vector2
    {
        // Valores iniciales en la propia declaracion: Vector2{} deja X e Y a 0.
        float X = 0.0f;
        float Y = 0.0f;

        // Operadores compuestos (+=, -=...): son METODOS porque modifican el objeto de la
        // izquierda (*this). Devuelven Vector2& (referencia a si mismo) para poder encadenar.
        // "const Vector2&" = referencia constante: evita copiar el argumento y no lo modifica.
        Vector2& operator+=(const Vector2& Other);
        Vector2& operator-=(const Vector2& Other);
        Vector2& operator*=(float Scalar); // float va por valor: copiarlo es tan barato como pasar una referencia.
        Vector2& operator/=(float Scalar);

        // "const" tras los parentesis = promete no modificar ESTE objeto, asi puede llamarse
        // sobre vectores const.
        float Dot(const Vector2& Other) const;
        // Componente Z del producto vectorial si se extienden ambos vectores a 3D con z=0.
        // Su signo indica si "Other" queda a la izquierda (+) o a la derecha (-) de este vector.
        float Cross(const Vector2& Other) const;

        float LengthSquared() const;
        float Length() const;

        // Vector unitario en la misma direccion. Devuelve {0, 0} si la longitud es 0.
        // Devuelve por VALOR porque crea un vector nuevo (no existe ya en ningun sitio).
        Vector2 Normalized() const;
    };

    // Operadores binarios (+, -, *, /): funciones LIBRES (fuera de la clase) porque crean un
    // valor nuevo sin modificar a nadie. Asi tambien funciona "2.0f * v" (escalar a la
    // izquierda), imposible como metodo: no podemos anadir metodos a float. Por eso
    // operator* aparece dos veces (vector*escalar y escalar*vector).
    // El primer parametro va POR VALOR a proposito: recibimos una copia, la modificamos y la devolvemos.
    Vector2 operator+(Vector2 Lhs, const Vector2& Rhs);
    Vector2 operator-(Vector2 Lhs, const Vector2& Rhs);
    Vector2 operator-(const Vector2& InVector); // Sobrecarga con un solo parametro = menos unario (-v).
    Vector2 operator*(Vector2 InVector, float Scalar);
    Vector2 operator*(float Scalar, Vector2 InVector);
    Vector2 operator/(Vector2 InVector, float Scalar);

    // Comparacion exacta (bit a bit). Para vectores resultantes de operaciones
    // en punto flotante encadenadas, usa NearlyEqual en su lugar.
    bool operator==(const Vector2& Lhs, const Vector2& Rhs);
    bool operator!=(const Vector2& Lhs, const Vector2& Rhs);

    float DistanceSquared(const Vector2& A, const Vector2& B);
    float Distance(const Vector2& A, const Vector2& B);

    // Compara dos vectores permitiendo un margen de error (distancia euclidea <= epsilon).
    // El valor por defecto (= 0.0001f) solo se escribe aqui, en la declaracion, no en el .cpp.
    bool NearlyEqual(const Vector2& A, const Vector2& B, float Epsilon = 0.0001f);
}
