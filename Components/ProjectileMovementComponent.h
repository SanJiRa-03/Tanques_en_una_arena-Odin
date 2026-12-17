#pragma once

#include "Components/Component.h"
#include "Core/Vector2.h"

namespace Engine
{
    class Arena;

    //[CAMBIO TANQUES] Componente propio con Tick: mueve la bala en línea recta y la hace rebotar en las paredes. Es el giro del juego, poder disparar a banda como en el billar.
    //Solo lo tienen las balas del servidor, porque el servidor decide por dónde va cada bala. Los clientes no simulan nada, solo ven las posiciones del WorldState.
    //No destruye la bala, solo marca bExpired. Si la destruyera dentro del Tick se borraría un hijo del vector que se está recorriendo (el aviso del apartado 4.3 del enunciado).
    //La destruye el GameMode después del Tick de la escena.
    class ProjectileMovementComponent : public Component
    {
    public:
        ProjectileMovementComponent(Actor& InOwner, const Arena& InArena, const Vector2& InVelocity, float InRadius);

        //Al tener su propio Tick, HasCustomTick<ProjectileMovementComponent> es true y el Actor lo llama cada frame.
        void Tick(float DeltaTime) override;

        int GetBounceCount() const;
        bool IsExpired() const;

    private:
        //Referencia porque la arena existe toda la partida y no cambia (como Component::Owner). const porque la bala solo mira las paredes.
        const Arena& GameArena;
        Vector2 Velocity;
        float Radius;
        float TimeAlive = 0.0f;
        int BounceCount = 0;
        bool bExpired = false;
    };
}
