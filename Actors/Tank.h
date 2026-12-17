#pragma once

#include "Actors/Character.h"
#include "Core/Vector2.h"

#include <SFML/Graphics/Color.hpp>

namespace Engine
{
    class CircleRenderComponent;
    class ColliderComponent;
    class HealthBar;
    class HealthComponent;
    class TankTurret;

    // ACTOR PROPIO: el tanque de un jugador. HEREDA de Character (herencia publica: un Tank ES un
    // Character, y por tanto un Actor), asi reaprovecha su dibujo (circulo) y su interpolacion
    // remota, y anade lo propio del juego:
    //
    //   Componentes: CircleRender + ReplicatedMovement (de Character) + Collider + Health.
    //   Hijos (R9):  Turret (canon) y HealthBar (barra de vida).
    //   La Crown (corona) se le cuelga solo cuando es el rey.
    //
    // Roles de red (igual que Character):
    //   Authority       -> en el servidor.
    //   AutonomousProxy -> MI tanque en MI cliente (lo mueve el PlayerController).
    //   SimulatedProxy  -> los tanques de los demas en mi cliente.
    class Tank : public Character
    {
    public:
        Tank(std::string InName, const sf::Color& InColor);

        // Solo hace algo en los SimulatedProxy: orienta el canon hacia donde se mueven
        // (no enviamos la direccion de apuntado por red: la deducimos del movimiento).
        void OnTick(float DeltaTime) override;

        // Coloca el tanque DE GOLPE (aparecer / reaparecer): posicion y posicion replicada a la
        // vez (para que la interpolacion no lo "arrastre" por la arena) y el canon mirando a LookAt.
        void TeleportTo(const Vector2& NewPosition, const Vector2& LookAt);

        // Hacia donde apunta el canon (vector unitario). Lo fija el PlayerController en mi tanque.
        void SetAimDirection(const Vector2& NewDirection);
        const Vector2& GetAimDirection() const;

        // Pareja const / no const (como Actor::GetTransform).
        HealthComponent& GetHealth();
        const HealthComponent& GetHealth() const;
        bool IsDead() const;

        const ColliderComponent& GetCollider() const;

        // Actualiza lo que se VE segun la vida: barra y color (gris si esta caido).
        void RefreshHealthVisuals();

        // Fin de partida: los perdedores se ven grises.
        void ShowAsDefeated();

    private:
        sf::Color BaseColor;
        Vector2 AimDirection{ 1.0f, 0.0f };
        Vector2 LastPosition; // Para deducir hacia donde se mueve un tanque remoto.
        bool bHasLastPosition = false; // El primer frame aun no hay "posicion anterior".

        // Raw pointers NO propietarios. Los componentes los posee el vector Components y los
        // hijos (Turret, Bar) el vector Children: todos viven exactamente lo mismo que el
        // tanque, asi que nunca quedan colgando. Son punteros (no referencias) porque se
        // asignan en el CUERPO del constructor, despues de crearlos.
        CircleRenderComponent* Body = nullptr;
        ColliderComponent* Collider = nullptr;
        HealthComponent* Health = nullptr;
        TankTurret* Turret = nullptr;
        HealthBar* Bar = nullptr;
    };
}
