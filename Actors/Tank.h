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

    //[CAMBIO TANQUES] Actor propio: el tanque de cada jugador. Hereda de Character (herencia pública: un Tank es un Character), así aprovecho su círculo y su interpolación.
    //Preferí heredar a copiar Character porque el GameMode del proyecto base ya sabía crear y replicar personajes, y el tanque es un personaje con más cosas.
    //Componentes: CircleRenderComponent (viene de Character), ColliderComponent y HealthComponent.
    //Hijos (R9): Turret (el cañón) y HealthBar. La Crown se le cuelga solo cuando es el rey.
    //Roles: Authority en el servidor, AutonomousProxy para mi tanque en mi cliente (lo mueve el PlayerController) y SimulatedProxy para los tanques de los demás.
    class Tank : public Character
    {
    public:
        Tank(std::string InName, const sf::Color& InColor);

        //Primero deja que Character interpole y luego, en los SimulatedProxy, gira el cañón hacia donde se mueven.
        //La dirección del cañón de los demás no la mando por red, la saco de su movimiento. Así me ahorro un mensaje que se mandaría muchas veces por segundo.
        void OnTick(float DeltaTime) override;

        //Pone el tanque de golpe al aparecer o reaparecer: cambia la posición y la posición replicada a la vez para que la interpolación no lo arrastre por la arena, y gira el cañón hacia LookAt.
        void TeleportTo(const Vector2& NewPosition, const Vector2& LookAt);

        //Hacia dónde apunta el cañón (vector unitario). En mi tanque lo pone el PlayerController.
        void SetAimDirection(const Vector2& NewDirection);
        const Vector2& GetAimDirection() const;

        //Una versión const y otra no, como Actor::GetTransform: el servidor cambia la vida y el resto solo la lee.
        HealthComponent& GetHealth();
        const HealthComponent& GetHealth() const;
        bool IsDead() const;

        const ColliderComponent& GetCollider() const;

        //Actualiza la barra y el color según la vida (gris si está caído).
        void RefreshHealthVisuals();

        //Al acabar la partida los que pierden se ven grises.
        void ShowAsDefeated();

    private:
        sf::Color BaseColor; //Me guardo el color del jugador para devolvérselo al reaparecer.
        Vector2 AimDirection{ 1.0f, 0.0f };
        Vector2 LastPosition; //Para saber hacia dónde se mueve un tanque de otro jugador.
        bool bHasLastPosition = false; //En el primer frame todavía no hay posición anterior con la que comparar.

        //Punteros que no son dueños: los componentes son del vector Components y los hijos del vector Children, y todos viven lo mismo que el tanque.
        //Son punteros y no referencias porque los asigno dentro del constructor, después de crearlos.
        CircleRenderComponent* Body = nullptr;
        ColliderComponent* Collider = nullptr;
        HealthComponent* Health = nullptr;
        TankTurret* Turret = nullptr;
        HealthBar* Bar = nullptr;
    };
}
