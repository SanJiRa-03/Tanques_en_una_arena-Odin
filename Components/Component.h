#pragma once

#include <type_traits> // std::is_same_v (usado en HasCustomTick)

namespace Engine
{
    // Forward Declaration: Component solo guarda una REFERENCIA a Actor, asi que no hace falta
    // incluir Actor.h (que a su vez incluye este fichero: incluirlo crearia un ciclo de includes).
    class Actor;

    // Clase base de cualquier componente que se puede anadir a un Actor.
    // Un componente encapsula un aspecto concreto de su comportamiento
    // (transform, render, etc.) en vez de meterlo todo dentro de Actor.
    class Component
    {
    public:
        // "explicit": se llama con un solo argumento (ver Actor::Actor). Pide el dueño: un
        // componente no tiene sentido sin Actor.
        explicit Component(Actor& InOwner);

        // Virtual por la misma razon que en Actor: los componentes se borran a traves de
        // unique_ptr<Component> (puntero a la base). Las subclases (TransformComponent,
        // RectangleRenderComponent...) NO lo repiten: un destructor es virtual automaticamente
        // si el de la base lo es, y el generado por el compilador ya hace lo correcto.
        virtual ~Component() = default;

        // Copia prohibida: el componente guarda una referencia a SU Actor y este lo conoce a
        // el; copiarlo daria dos componentes con el mismo dueño. (Ademas, una referencia como
        // miembro impide la asignacion.) Las subclases heredan esta prohibicion sin repetirla.
        Component(const Component&) = delete;
        Component& operator=(const Component&) = delete;

        // Punto de extension para la logica propia de cada componente concreto.
        // Por defecto no hace nada: los componentes que NO declaran su propio
        // Tick se detectan en tiempo de compilacion (ver HasCustomTick) para
        // que Actor no pierda tiempo recorriendolos cada frame.
        // No es "= 0" (puro) a proposito: asi las subclases que no necesitan Tick no tienen que
        // escribir un metodo vacio, y HasCustomTick puede distinguirlas.
        virtual void Tick(float DeltaTime);

        // Es "const" y devuelve Actor& (no const): la constancia del Component no se propaga al
        // Actor al que referencia.
        Actor& GetOwner() const;

    private:
        // REFERENCIA (no puntero): el dueno siempre existe y nunca cambia. Una referencia
        // obliga a inicializarla en la lista de inicializacion del constructor y no puede
        // reasignarse ni ser nula. Actor::Parent, en cambio, es puntero porque PUEDE ser nulo.
        Actor& Owner;
    };

    // true si T declara su propio Tick (distinto del Component::Tick por defecto).
    // Variable plantilla evaluada al compilar: decltype(&T::Tick) es el tipo del puntero al
    // metodo; si T no lo sobrescribe, resuelve al de Component y ambos tipos son iguales.
    // "inline constexpr" permite definirla en un .h sin duplicados.
    template <typename T>
    inline constexpr bool HasCustomTick = !std::is_same_v<decltype(&T::Tick), decltype(&Component::Tick)>;
}
