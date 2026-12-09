#pragma once

// Include completo: Scene guarda un unique_ptr<Actor> y su destructor (generado por el
// compilador) necesita conocer Actor por completo. Kernel, en cambio, tiene que escribir su
// destructor a mano porque ALLI el tipo (sf::RenderWindow) solo esta declarado, no definido.
#include "Core/Actor.h"

#include <memory>

namespace sf
{
    class RenderWindow;
}

namespace Engine
{
    // Contiene el grafo de escena del mundo a traves de un root Actor.
    //
    // No declara destructor, copia ni asignacion: los miembros se limpian solos
    // (RAII - Resource Acquisition Is Initialization) y, al contener un unique_ptr,
    // el compilador ya hace que Scene no sea copiable. La clase Kernel las declara/borra
    // explicitamente:es una decision de estilo; en ambos casos el resultado es el mismo (no copiable).
    class Scene
    {
    public:
        Scene();

        void Tick(float DeltaTime);
        void Render(sf::RenderWindow& Window);

        // Pareja const / no const, como Actor::GetTransform.
        Actor& GetRoot();
        const Actor& GetRoot() const;

    private:
        // El arbol POSEE a la raiz (unique_ptr). Podria ser un Actor por valor (Actor Root);
        // se usa unique_ptr por homogeneidad con los hijos de Actor.
        std::unique_ptr<Actor> Root;
    };
}
