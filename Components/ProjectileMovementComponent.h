#pragma once

#include "Components/Component.h"
#include "Core/Vector2.h"

namespace Engine
{
    class Arena;

    // COMPONENTE PROPIO 4 (con Tick): mueve una bala en linea recta y la hace REBOTAR en las
    // paredes de la arena. Es el "giro" del juego: se puede disparar a banda, como en el billar.
    //
    // Solo se le anade a los proyectiles del SERVIDOR (autoridad): el servidor decide por donde
    // va cada bala y cuando rebota. Los clientes no simulan nada, solo ven las posiciones que
    // llegan por WorldState (y las suavizan con ReplicatedMovementComponent).
    //
    // Este componente NO destruye la bala: solo marca bExpired. Destruir un actor dentro de un
    // Tick romperia el recorrido del arbol (se borraria un elemento del vector que se esta
    // recorriendo). Quien la destruye es el GameMode, DESPUES del Tick de la escena.
    class ProjectileMovementComponent : public Component
    {
    public:
        ProjectileMovementComponent(Actor& InOwner, const Arena& InArena, const Vector2& InVelocity, float InRadius);

        void Tick(float DeltaTime) override;

        int GetBounceCount() const;
        bool IsExpired() const;

    private:
        // REFERENCIA: la arena existe siempre durante toda la partida y nunca cambia
        // (igual que Component::Owner). Es const: la bala solo CONSULTA las paredes.
        const Arena& GameArena;
        Vector2 Velocity;
        float Radius;
        float TimeAlive = 0.0f;
        int BounceCount = 0;
        bool bExpired = false;
    };
}
