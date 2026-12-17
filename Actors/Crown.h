#pragma once

#include "Core/Actor.h"

namespace Engine
{
    // ACTOR PROPIO: la corona del "Rey de la Arena". La lleva colgada (como HIJA) el tanque del
    // jugador que es rey en ese momento (R9). Cuando cambia el rey, el GameMode del cliente la
    // quita del tanque viejo y crea una nueva en el tanque nuevo.
    //
    // Solo visual (cliente): QUIEN es el rey lo decide el servidor y lo comunica con KingChanged.
    class Crown : public Actor
    {
    public:
        explicit Crown(float InTankRadius);
    };
}
