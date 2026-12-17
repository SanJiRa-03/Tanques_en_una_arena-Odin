#pragma once

#include "Core/Actor.h"

namespace Engine
{
    // Forward declaration: solo guardamos una REFERENCIA a Character, no hace falta su definicion
    // completa aqui (el .cpp si incluye Character.h porque llama a sus metodos).
    class Character;
	class NetDriver;

    // Actor sin representacion visual que traduce el input del jugador
    // en movimiento sobre el Character que posee.
    class PlayerController : public Actor
    {
    public:
        // Sin "explicit": tiene 2 parametros obligatorios.
        PlayerController(Character& InCharacter, float InSpeed, NetDriver& InNetDriver);

        // Publico (no protegido): Actor::AddChild necesita poder inspeccionar
        // OnTick de cualquier subclase para saber si necesita ser recorrida
        // cada frame (ver HasCustomOnTick en Actor.h).
        // "override" comprueba que sobrescribe Actor::OnTick. Al declarar su propio OnTick,
        // HasCustomOnTick<PlayerController> es true: este SI se recorre cada frame.
        void OnTick(float DeltaTime) override;

    private:
        // REFERENCIA (no puntero): siempre hay un Character controlado, nunca es nulo ni
        // cambia. Por eso hay que inicializarla en la lista de inicializacion del constructor.
        // No es unique_ptr: el Character NO es de este actor, pertenece al arbol de escena.
        Character& ControlledCharacter;		
        float Speed;
        NetDriver& Driver;
    };
}
