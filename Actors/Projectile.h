#pragma once

#include "Core/Actor.h"
#include "Core/Vector2.h"

#include <SFML/Graphics/Color.hpp>

#include <cstdint>

namespace Engine
{
    class Arena;
    class ColliderComponent;
    class ProjectileMovementComponent;

    //[CAMBIO TANQUES] Actor propio replicado y controlado por el servidor (el del requisito R3): la bala.
    //En el servidor (Authority) la crea el GameMode cuando acepta un disparo, la mueve y la hace rebotar con ProjectileMovementComponent, mira si toca un tanque y la destruye.
    //En los clientes (SimulatedProxy) se crea al llegar SpawnProjectile y solo se dibuja donde dice el WorldState, suavizada con ReplicatedMovementComponent.
    //Componentes: CircleRenderComponent (dibujo), ColliderComponent (choques), ReplicatedMovementComponent (suavizado) y, solo en el servidor, ProjectileMovementComponent (movimiento).
    class Projectile : public Actor
    {
    public:
        Projectile(std::uint32_t InOwnerId, const sf::Color& InColor);

        //Solo servidor: le pone el movimiento a la bala. Se llama una vez nada más crearla.
        //Lo hice como un método aparte y no en el constructor para usar la misma clase en servidor y cliente sin meter un #ifdef dentro.
        void EnableServerMovement(const Arena& InArena, const Vector2& InVelocity);

        //De quién es la bala (para darle los puntos y para el rebote propio).
        std::uint32_t GetOwnerId() const;

        //Para el GameMode del servidor. En los clientes devuelven 0 y false porque allí la bala no se mueve sola.
        int GetBounceCount() const;
        bool IsExpired() const;

        const ColliderComponent& GetCollider() const;

    private:
        std::uint32_t OwnerId;

        //Punteros a mis propios componentes; el dueño es el vector Components del Actor.
        ColliderComponent* Collider = nullptr;
        //En los clientes es nullptr porque allí la bala no se simula, por eso es un puntero y no una referencia.
        ProjectileMovementComponent* Movement = nullptr;
    };
}
