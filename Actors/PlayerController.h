#pragma once

#include "Core/Actor.h"

namespace Engine
{
    // Forward declaration: solo guardamos una REFERENCIA a Character, no hace falta su definicion
    // completa aqui (el .cpp si incluye Character.h porque llama a sus metodos).
    //[CAMBIO TANQUES] Ahora no guardo un Character sino un Tank, la Arena y el NetDriver, y los tres van declarados así por el mismo motivo.
    class Arena;
    class NetDriver;
    class Tank;

    // Actor sin representacion visual que traduce el input del jugador
    // en movimiento sobre el Character que posee.
    //[CAMBIO TANQUES] Ahora controla un Tank (que es un Character) y solo existe en el cliente para mi tanque: WASD o flechas para moverse sin atravesar paredes (IsKeyHeld) y Espacio para pedir un disparo (IsKeyJustPressed + Fire).
    //Le paso la Arena para chocar con las paredes y el NetDriver porque en Odin los actores no tienen acceso a la red, y el disparo tiene que llegar al servidor.
    class PlayerController : public Actor
    {
    public:
        // Sin "explicit": tiene 2 parametros obligatorios.
        //[CAMBIO TANQUES] Ahora son 4 (tanque, arena, red y velocidad), así que sigue sin hacer falta explicit.
        PlayerController(Tank& InTank, const Arena& InArena, NetDriver& InDriver, float InSpeed);

        // Publico (no protegido): Actor::AddChild necesita poder inspeccionar
        // OnTick de cualquier subclase para saber si necesita ser recorrida
        // cada frame (ver HasCustomOnTick en Actor.h).
        // "override" comprueba que sobrescribe Actor::OnTick. Al declarar su propio OnTick,
        // HasCustomOnTick<PlayerController> es true: este SI se recorre cada frame.
        void OnTick(float DeltaTime) override;

        //[CAMBIO TANQUES] Al acabar la partida el GameMode quita el disparo y lo vuelve a poner en la revancha. El servidor ya los ignoraría, pero así no mando mensajes que no sirven.
        void SetFiringEnabled(bool bEnabled);

    private:
        //[CAMBIO TANQUES] Separé el OnTick en dos funciones cortas: una para moverse y otra para disparar.
        void UpdateMovement(float DeltaTime);
        void UpdateFiring(float DeltaTime);

        // REFERENCIA (no puntero): siempre hay un Character controlado, nunca es nulo ni
        // cambia. Por eso hay que inicializarla en la lista de inicializacion del constructor.
        // No es unique_ptr: el Character NO es de este actor, pertenece al arbol de escena.
        //[CAMBIO TANQUES] Lo mismo pasa con el tanque y la arena (son del árbol de escena) y con el NetDriver (es del Kernel): existen siempre mientras exista el PlayerController.
        Tank& ControlledTank;
        const Arena& GameArena; //const porque solo miro las paredes.
        NetDriver& Driver;

        float Speed;
        float FireCooldown = 0.0f; //[CAMBIO TANQUES] Tiempo que falta para poder volver a disparar, con DeltaTime para no depender de los FPS.
        bool bCanFire = true; //[CAMBIO TANQUES] Empieza por b porque es un booleano, como pide la convención del proyecto.
    };
}
