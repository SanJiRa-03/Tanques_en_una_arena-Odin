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

    // ACTOR PROPIO REPLICADO Y CONTROLADO POR EL SERVIDOR (requisito R3): una bala.
    //
    //   SERVIDOR (Authority): la crea al validar un disparo, la mueve y la hace rebotar
    //     (ProjectileMovementComponent), comprueba si toca a un tanque y la destruye.
    //   CLIENTES (SimulatedProxy): la crean al recibir SpawnProjectile y solo la DIBUJAN en
    //     la posicion que llega por WorldState, suavizada con ReplicatedMovementComponent.
    //
    // Componentes: CircleRender (dibujo) + Collider (choques) + ReplicatedMovement (suavizado)
    // y, solo en el servidor, ProjectileMovement (simulacion).
    class Projectile : public Actor
    {
    public:
        Projectile(std::uint32_t InOwnerId, const sf::Color& InColor);

        // Solo servidor: anade la simulacion fisica. Se llama una vez, justo despues de crearla.
        void EnableServerMovement(const Arena& InArena, const Vector2& InVelocity);

        // De quien es la bala (para dar los puntos al acertar).
        std::uint32_t GetOwnerId() const;

        // Consultas para el GameMode del servidor. En los clientes devuelven 0 / false.
        int GetBounceCount() const;
        bool IsExpired() const;

        const ColliderComponent& GetCollider() const;

    private:
        std::uint32_t OwnerId;

        // Raw pointers NO propietarios a nuestros propios componentes (los posee Components).
        ColliderComponent* Collider = nullptr;
        // nullptr en los clientes: alli la bala no se simula. Por eso es puntero y no referencia.
        ProjectileMovementComponent* Movement = nullptr;
    };
}
