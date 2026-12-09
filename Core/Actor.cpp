#include "Core/Actor.h"
#include "Components/TransformComponent.h"
#include "Components/RenderComponent.h"

#include <algorithm> // std::find_if

namespace Engine
{
    
    Actor::Actor(std::string InName)
        : Name(std::move(InName))
    {
        // Todo Actor tiene siempre Transform. Se hace en el cuerpo porque AddComponent usa los
        // vectores Components/TickableComponents, que ya estan construidos en este punto.
        // "&" obtiene la direccion del componente (AddComponent devuelve una referencia).
        ActorTransform = &AddComponent<TransformComponent>();
    }

    void Actor::Tick(float DeltaTime)
    {
        if (bCanEverTick)
        {
            OnTick(DeltaTime);
        }

        // Solo los componentes que declaran Tick estan en esta lista (ver AddComponent).
        for (Component* TickableComponent : TickableComponents)
        {
            TickableComponent->Tick(DeltaTime);
        }

        // "&": recorremos por referencia; un unique_ptr no se puede copiar, el bucle fallaria al compilar.
        for (std::unique_ptr<Actor>& Child : Children)
        {
            Child->Tick(DeltaTime);
        }
    }

    void Actor::Render(sf::RenderWindow& Window)
    {
        for (std::unique_ptr<Component>& ComponentPtr : Components)
        {
            // dynamic_cast pregunta en ejecucion: "este Component, es tambien un RenderComponent?".
            // Si lo es devuelve el puntero convertido; si no, nullptr y el "if" lo salta.
            // (la declaracion dentro del if limita el alcance de Renderable a ese bloque).
            if (RenderComponent* Renderable = dynamic_cast<RenderComponent*>(ComponentPtr.get()))
            {
                Renderable->Render(Window);
            }
        }

        for (std::unique_ptr<Actor>& Child : Children)
        {
            Child->Render(Window);
        }
    }

    void Actor::RemoveChild(Actor* Child)
    {
        // find_if busca el primer elemento para el que la lambda devuelva true y devuelve un
        // "iterador" (algo parecido a un puntero a ese elemento, o end() si no hay ninguno).
        // Lambda: funcion anonima. "[Child]" = captura la variable Child (por copia) para poder
        // usarla dentro. El tipo del iterador es largo; se escribe explicito para ver que es.
        std::vector<std::unique_ptr<Actor>>::iterator It = std::find_if(Children.begin(), Children.end(),
            [Child](const std::unique_ptr<Actor>& Candidate)
            {
                // .get() devuelve el puntero crudo que guarda el unique_ptr, sin cederlo.
                return Candidate.get() == Child;
            });

        if (It != Children.end())
        {
            // erase quita el unique_ptr del vector y, al destruirse, borra el Actor hijo.
            Children.erase(It);
        }
    }

    Transform& Actor::GetTransform()
    {
        return ActorTransform->GetTransform();
    }

    
    const Transform& Actor::GetTransform() const
    {
        return ActorTransform->GetTransform();
    }

    Vector2 Actor::GetWorldPosition() const
    {
        Vector2 WorldPosition = ActorTransform->GetTransform().GetPosition();

        if (Parent != nullptr)
        {
            // Recursion: recorro el arbol hacia arriba sumando las posiciones de todos mis ancestros.
            // Recursivo quiere decir que se llama a esta misma funcion pero en el padre.
            WorldPosition += Parent->GetWorldPosition();
        }

        return WorldPosition;
    }

    const std::string& Actor::GetName() const
    {
        return Name;
    }

    Actor* Actor::GetParent() const
    {
        return Parent;
    }

    const std::vector<std::unique_ptr<Actor>>& Actor::GetChildren() const
    {
        return Children;
    }

    std::uint32_t Actor::GetNetId() const
    {
        return NetId;
    }

    void Actor::SetNetId(std::uint32_t NewNetId)
    {
        NetId = NewNetId;
    }

    NetRole Actor::GetNetRole() const
    {
        return Role;
    }

    void Actor::SetNetRole(NetRole NewRole)
    {
        Role = NewRole;
    }

    const Vector2& Actor::GetReplicatedPosition() const
    {
        return ReplicatedPosition;
    }

    void Actor::SetReplicatedPosition(const Vector2& NewPosition)
    {
        ReplicatedPosition = NewPosition;
    }

    // Implementacion por defecto: no hace nada. El nombre del parametro va comentado para
    // indicar al compilador que no se usa a proposito (evita un aviso de "parametro sin usar").
    void Actor::OnTick(float /*DeltaTime*/)
    {
    }
}
