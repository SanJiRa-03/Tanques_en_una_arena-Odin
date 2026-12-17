#pragma once

#include "Core/Actor.h"

namespace Engine
{
    // Forward declarations: solo guardamos REFERENCIAS a estas clases, no hace falta su
    // definicion completa aqui (el .cpp si las incluye porque llama a sus metodos).
    class Arena;
    class NetDriver;
    class Tank;

    // Actor sin representacion visual que traduce el input del jugador (SOLO existe en el
    // cliente, y solo para MI tanque):
    //   - WASD / flechas -> mueve el tanque (IsKeyHeld) sin atravesar paredes y orienta el canon.
    //   - Espacio        -> pide disparar al servidor (IsKeyJustPressed + mensaje Fire).
    //
    // [CAMBIO TANQUES] Antes movia un Character. Ahora controla un Tank y necesita:
    //   - la Arena, para chocar con las paredes;
    //   - el NetDriver, porque los actores NO tienen acceso a la red por si mismos y disparar
    //     es una accion que tiene que llegar al servidor.
    class PlayerController : public Actor
    {
    public:
        // Sin "explicit": tiene varios parametros obligatorios.
        PlayerController(Tank& InTank, const Arena& InArena, NetDriver& InDriver, float InSpeed);

        // Publico (no protegido): Actor::AddChild necesita poder inspeccionar
        // OnTick de cualquier subclase para saber si necesita ser recorrida
        // cada frame (ver HasCustomOnTick en Actor.h).
        void OnTick(float DeltaTime) override;

        // Al acabar la partida el GameMode desactiva el disparo (el servidor ya lo ignoraria,
        // pero asi ni siquiera enviamos mensajes inutiles) y lo reactiva en la revancha.
        void SetFiringEnabled(bool bEnabled);

    private:
        void UpdateMovement(float DeltaTime);
        void UpdateFiring(float DeltaTime);

        // REFERENCIAS: el tanque, la arena y la red existen siempre mientras exista el
        // PlayerController y nunca cambian. No son unique_ptr: NO son suyos (el tanque y la
        // arena los posee el arbol de escena; el NetDriver, el Kernel).
        Tank& ControlledTank;
        const Arena& GameArena; // const: solo consultamos las paredes.
        NetDriver& Driver;

        float Speed;
        float FireCooldown = 0.0f; // Temporizador con DeltaTime (no depende de los FPS).
        bool bCanFire = true;
    };
}
