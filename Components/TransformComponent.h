#pragma once

#include "Components/Component.h"
#include "Core/Transform.h" // Completo: guardamos un Transform POR VALOR, hay que saber su tamaño.

namespace Engine
{
    // Componente obligatorio: todo Actor lo lleva (se lo anade el propio Actor
    // al construirse). Guarda la posicion, rotacion y escala locales.
    class TransformComponent : public Component
    {
    public:
        // "Constructor heredado": reutiliza tal cual el constructor de Component (Actor&), sin
        // reescribirlo. Aqui basta porque este componente no necesita parametros extra; los
        // componentes de render SI escriben el suyo propio (necesitan Size/Radius/Color).
        using Component::Component;

        // Pareja const / no const (ver Actor::GetTransform). Devuelven por referencia para
        // que quien llame modifique el Transform real, no una copia.
        Transform& GetTransform();
        const Transform& GetTransform() const;

        // No declara destructor, copia ni Tick: hereda lo de Component (destructor virtual,
        // copia prohibida, Tick vacio). Por no declarar Tick, HasCustomTick<TransformComponent>
        // es false y Actor no lo recorre cada frame.

    private:
        Engine::Transform LocalTransform;
    };
}
