#pragma once

// Aqui hacen falta los includes COMPLETOS (no basta una forward declaration):
// - Component.h: el destructor por defecto de Actor (en este .h) destruye un
//   vector<unique_ptr<Component>>, y para ello Component debe estar completamente definido.
// - Transform.h: quien llame a GetTransform().SetPosition(...) necesita conocer Transform.
#include "Components/Component.h"
#include "Core/Net/NetTypes.h" // NetRole (el rol de red es un miembro por valor: hay que conocer el tipo).
#include "Core/Transform.h"

#include <memory>      // std::unique_ptr, std::make_unique
#include <string>
#include <type_traits> // std::is_same_v (usado en HasCustomOnTick)
#include <utility>     // std::move, std::forward
#include <vector>

// Forward declaration: solo decimos "existe una clase sf::RenderWindow" sin traer todo SFML.
// Basta porque aqui solo la usamos por REFERENCIA (Render(sf::RenderWindow&)). Asi los
// ficheros que incluyen Actor.h no pagan el coste de compilar los headers de SFML.
namespace sf
{
    class RenderWindow;
}

namespace Engine
{
    // Forward declaration: solo guardamos un PUNTERO a TransformComponent
    // (ActorTransform), y para eso no hace falta conocer su definicion completa.
    class TransformComponent;

    // Nodo del grafo de escena. Cada Actor lleva siempre un TransformComponent
    // (añadido automaticamente al construirse) y puede tener componentes
    // adicionales (p.ej. de render), ademas de un padre y varios hijos que
    // forman la jerarquia del mundo.
    class Actor
    {
    public:
        // "explicit": se puede llamar con UN argumento (el nombre), y sin explicit el compilador
        // aceptaria conversiones silenciosas std::string -> Actor. Contrasta con Transform o
        // Kernel, cuyos constructores exigen varios argumentos y no tienen ese riesgo.
        // El nombre va POR VALOR y luego se mueve (std::move) al miembro: es el patron para
        // parametros que se van a GUARDAR (una sola copia, o ninguna si el llamador pasa un temporal).
        // Kernel recibe su titulo como "const std::string&" porque solo lo lee, no lo guarda.
        explicit Actor(std::string InName = "Actor");

        // Destructor VIRTUAL: imprescindible en clases base polimorficas. Los actores se guardan
        // y se borran a traves de unique_ptr<Actor> (puntero a la BASE); sin "virtual", borrar un
        // Cube por ese puntero solo ejecutaria el destructor de Actor (comportamiento indefinido).
        // "= default": el compilador genera el cuerpo (destruir los miembros: hijos, componentes...);
        // lo declaramos solo para marcarlo virtual. Notar el contraste con la clase Transform que
        // no lo necesita porque no se hereda de el.
        virtual ~Actor() = default;

        // Copia y asignacion PROHIBIDAS (= delete) por dos motivos:
        // 1) el Actor tiene "identidad"(su Parent, los hijos y los componentes apuntan a EL, a su
        // direccion de memoria; una copia dejaria punteros colgando o duplicaria el arbol)
        // 2) posee unique_ptr, que son unicos. Aunque el compilador ya las deshabilitaria, borrarlas
        // expresa la intencion y da un error claro. Las clases Transform y Vector2 NO borran estos metodos,
        // son valores y copiarlos es lo normal.
        Actor(const Actor&) = delete;
        Actor& operator=(const Actor&) = delete;

        // Recorre el arbol haciendo Tick a este Actor (solo si declara OnTick) y
        // a sus componentes tickables (ver HasCustomTick/HasCustomOnTick), y
        // luego recorre sus hijos. Los hijos siempre se recorren, tengan o no
        // logica propia, porque pueden tener descendientes que si la tengan.
        // "virtual": las subclases podrian sobrescribirlo (hoy nadie lo hace; el punto de
        // extension habitual es OnTick).
        virtual void Tick(float DeltaTime);

        // Render NO es virtual: el dibujo se personaliza añadiendo componentes (RenderComponent),
        // no sobrescribiendo este metodo.
        void Render(sf::RenderWindow& Window);

        // Crea un componente de tipo T, se lo añade a este Actor y devuelve una referencia.
        //
        // Es un template: el compilador genera una version por cada T usado
        // (AddComponent<TransformComponent>, AddComponent<CircleRenderComponent>...). Por eso su
        // cuerpo esta aqui, en el .h: el compilador debe verlo en cada sitio donde se use.
        // "ArgTypes&&... Args" es un "parameter pack": cualquier numero de argumentos que se reenvian
        // tal cual (std::forward, "perfect forwarding") al constructor de T, sin copias de mas.
        template <typename T, typename... ArgTypes>
        T& AddComponent(ArgTypes&&... Args)
        {
            // *this = este Actor; es el primer argumento que exige el constructor de cualquier Component.
            std::unique_ptr<T> NewComponent = std::make_unique<T>(*this, std::forward<ArgTypes>(Args)...);
            T& ComponentRef = *NewComponent;

            // "if constexpr" se decide al COMPILAR: si T no declara su propio Tick, esta rama
            // ni siquiera se genera. HasCustomTick<T> esta definido en Component.h.
            if constexpr (HasCustomTick<T>)
            {
                TickableComponents.push_back(&ComponentRef);
            }

            // unique_ptr no se copia: se MUEVE al vector, que pasa a ser el dueño del componente.
            // ComponentRef sigue siendo valido porque el objeto vive en el heap y no se mueve.
            Components.push_back(std::move(NewComponent));
            return ComponentRef;
        }

        // Busca el primer componente de tipo T anadido a este Actor. nullptr si no existe.
        //
        // Devuelve T* (no const) pero la funcion es const (no modifica ESTE actor): 
        // dynamic_cast comprueba el tipo REAL en ejecucion y devuelve nullptr si no coincide
        // (solo funciona con clases polimorficas, es decir, con algun metodo virtual).
        template <typename T>
        T* GetComponent() const
        {
            // Referencia constante al unique_ptr: un unique_ptr NO se puede copiar, hay que
            // recorrerlo por referencia.
            for (const std::unique_ptr<Component>& ComponentPtr : Components)
            {
                if (T* Found = dynamic_cast<T*>(ComponentPtr.get()))
                {
                    return Found;
                }
            }

            return nullptr;
        }

        // Toma posesion de un Actor ya construido de tipo T y lo anade como hijo.
        // Plantilla para conocer el tipo REAL (Cube, PlayerController...) y poder consultar si
        // declara OnTick (con un unique_ptr<Actor> ese dato se habria perdido).
        // Definida mas abajo: necesita HasCustomOnTick, que a su vez necesita
        // que Actor::OnTick ya este declarado.
        // Recibe el unique_ptr POR VALOR: el llamador debe hacer std::move, dejando claro que cede
        // la propiedad.
        template <typename T>
        T* AddChild(std::unique_ptr<T> Child);

        void RemoveChild(Actor* Child);

        // Pareja de sobrecargas const / no const: con un Actor modificable se obtiene un
        // Transform modificable; con un Actor const, uno de solo lectura.
        Transform& GetTransform();
        const Transform& GetTransform() const;

        // Posicion acumulada resultante de aplicar la jerarquia de padres.
        // Devuelve por VALOR porque la CALCULA (no existe guardada en ningun sitio): no se puede
        // devolver una referencia a una variable local, dejaria de existir al salir de la funcion.
        Vector2 GetWorldPosition() const;

        // Devuelven referencias constantes al miembro para evitar copiar (std::string o vector son caros).
        const std::string& GetName() const;
        Actor* GetParent() const;
        const std::vector<std::unique_ptr<Actor>>& GetChildren() const;

        // Punto de extension para la logica propia de cada Actor concreto. Publico
        // (no protegido) para que HasCustomOnTick pueda inspeccionarlo en
        // cualquier subclase desde AddChild.
        virtual void OnTick(float DeltaTime);

        // --- Red (replicacion) ---------------------------------------------------------
        // NetId = identificador del actor EN LA RED: es el mismo numero en el servidor y en todos
        // los clientes, y por eso permite decir "mueve el actor 3". 0 = no replicado. (Las
        // direcciones de memoria no sirven: son distintas en cada ejecutable.)
        std::uint32_t GetNetId() const;
        void SetNetId(std::uint32_t NewNetId);

        // Rol de este actor en ESTA maquina (ver NetRole).
        NetRole GetNetRole() const;
        void SetNetRole(NetRole NewRole);

        // Ultima posicion que el servidor nos ha comunicado para este actor (solo la usan los
        // SimulatedProxy: el actor se acerca a ella suavemente, ver Character::OnTick).
        const Vector2& GetReplicatedPosition() const;
        void SetReplicatedPosition(const Vector2& NewPosition);

    private:
        std::string Name;

        // POSEE los componentes (unique_ptr = dueño unico; al destruirse el vector, se borran).
        // Se guardan como unique_ptr<Component> (puntero a la base) porque cada uno es de un
        // tipo distinto: eso es polimorfismo, y por eso Component necesita destructor virtual.
        std::vector<std::unique_ptr<Component>> Components;

        // Raw pointers (no propietarios) a los componentes de Components que tienen Tick.
        // No hay riesgo de colgar: los componentes viven mientras viva el Actor y no se eliminan.
        std::vector<Component*> TickableComponents;

        // Raw pointer no propietario: "atajo" al TransformComponent (que vive en Components)
        // para no buscarlo cada vez. Puntero y no referencia porque se asigna DESPUES de construir
        // el Actor (en el cuerpo del constructor); una referencia obligaria a inicializarla ya.
        TransformComponent* ActorTransform = nullptr;
        
        bool bCanEverTick = false;

        std::uint32_t NetId = 0;
        NetRole Role = NetRole::None;
        Vector2 ReplicatedPosition;

        // Puntero crudo no propietario al padre. Puntero y no referencia porque puede ser nullptr
        // (el Actor raiz no tiene padre) y se asigna despues. No es unique_ptr: el padre posee
        // al hijo, nunca al reves (seria un ciclo de propiedad).
        Actor* Parent = nullptr;

        // POSEE a los hijos. Los hijos son de tipos distintos (Cube, Character...): de nuevo
        // unique_ptr a la base Actor.
        std::vector<std::unique_ptr<Actor>> Children;
    };

    // true si T declara su propio OnTick (distinto del Actor::OnTick por defecto).
    // Template evaluado en tiempo de compilacion: decltype(&T::OnTick) es el tipo del
    // puntero al metodo; si T no lo sobrescribe, resuelve al de Actor y los tipos son iguales.
    // "inline constexpr": se puede definir en un .h sin duplicados y su valor se conoce al compilar.
    template <typename T>
    inline constexpr bool HasCustomOnTick = !std::is_same_v<decltype(&T::OnTick), decltype(&Actor::OnTick)>;

    // Definicion de AddChild fuera de la clase (despues de HasCustomOnTick, que necesita).
    // Sigue en el .h porque es una plantilla.
    template <typename T>
    T* Actor::AddChild(std::unique_ptr<T> Child)
    {
        // Un metodo de Actor puede acceder a los miembros PRIVADOS de otro Actor (Child).
        Child->Parent = this;
        Child->bCanEverTick = HasCustomOnTick<T>;

        // Guardamos el puntero ANTES del move: despues, Child (el unique_ptr) queda vacio,
        // pero el raw pointer sigue apuntando al sitio correcto.
        T* RawPointer = Child.get();
        Children.push_back(std::move(Child));
        return RawPointer;
    }
}
