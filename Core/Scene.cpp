#include "Core/Scene.h"

namespace Engine
{
    // make_unique<Actor>("Root") crea el Actor raiz en el heap; el unique_ptr lo posee.
    Scene::Scene()
        : Root(std::make_unique<Actor>("Root"))
    {
    }

    void Scene::Tick(float DeltaTime)
    {
        // Root es un puntero (unique_ptr): "->" llama al metodo del objeto al que apunta.
        Root->Tick(DeltaTime);
    }

    void Scene::Render(sf::RenderWindow& Window)
    {
        Root->Render(Window);
    }

    Actor& Scene::GetRoot()
    {
        // "*" desreferencia el puntero: devuelve el objeto Actor (como referencia), no el puntero.
        return *Root;
    }

    const Actor& Scene::GetRoot() const
    {
        return *Root;
    }
}
