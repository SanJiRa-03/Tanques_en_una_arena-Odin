#pragma once

#include "Core/Vector2.h"

namespace Engine
{
    // Guarda la posicion, rotacion y escala locales de un Actor dentro del grafo de escena.
    //
    // Es un tipo "valor" como Vector2: no tiene destructor propio ni virtual (nadie hereda de
    // el), y se puede copiar libremente (el compilador genera copia/asignacion correctas).
    // Contrasta con Actor/Component, que SI declaran destructor virtual y prohiben copiarse.
    class Transform
    {
    public:
        // Al declarar CUALQUIER otro constructor, el compilador deja de generar el de defecto;
        // "= default" le pide que lo genere de todos modos (usando los valores iniciales).
        Transform() = default;

        // Sin "explicit": necesita 3 argumentos, asi que no hay riesgo de conversiones implicitas
        // (explicit solo importa en constructores que se pueden llamar con un unico argumento).
        // Prefijo "In": evita que el parametro se llame igual que el miembro (Position, Scale...).
        Transform(const Vector2& InPosition, float InRotationDegrees, const Vector2& InScale);

        // Devuelve "const Vector2&": una referencia al miembro, sin copiarlo y de solo lectura.
        // Ojo: la referencia solo es valida mientras exista este Transform.
        // (Actor::GetWorldPosition devuelve por valor porque CALCULA un valor nuevo.)
        const Vector2& GetPosition() const;
        void SetPosition(const Vector2& NewPosition);
        void Translate(const Vector2& Delta);

        float GetRotation() const;
        void SetRotation(float Degrees);
        void Rotate(float DeltaDegrees);

        const Vector2& GetScale() const;
        void SetScale(const Vector2& NewScale);

    private:
        // Valores iniciales: posicion (0,0), sin rotar, escala (1,1) (es decir, "sin escalar").
        Vector2 Position{ 0.0f, 0.0f };
        float RotationDegrees = 0.0f;
        Vector2 Scale{ 1.0f, 1.0f };
    };
}
