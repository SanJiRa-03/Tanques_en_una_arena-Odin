#pragma once

#include "Core/Actor.h"

namespace Engine
{
    //[CAMBIO TANQUES] Actor propio: la corona del Rey de la Arena. Va colgada como hija del tanque que es rey (R9), así le sigue sin hacer nada más.
    //Cuando cambia el rey, el GameMode del cliente quita la corona del tanque viejo y crea otra en el nuevo.
    //Solo es visual y solo existe en el cliente. Quién es el rey lo decide el servidor y lo manda con KingChanged.
    class Crown : public Actor
    {
    public:
        //Pongo explicit porque se puede llamar con un solo argumento y no quiero que un float se convierta solo en una Crown.
        explicit Crown(float InTankRadius);
    };
}
