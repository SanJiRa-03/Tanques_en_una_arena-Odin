#pragma once

#include <cstdint>

namespace Engine
{
    //[CAMBIO TANQUES] Aquí están todas las constantes del juego, en un solo sitio, para no tener números sueltos por el código.
    //Las usan el servidor y los clientes, así los dos juegan con los mismos valores.
    //"inline constexpr" sirve para que las constantes puedan definirse en un header sin que el enlazador se queje de definiciones duplicadas.
    namespace GameRules
    {
        //Tanques:
        inline constexpr float TankRadius = 22.0f; //Tamaño del tanque (su radio en píxeles).
        inline constexpr float TankSpeed = 200.0f; //Velocidad en píxeles por segundo.
        inline constexpr std::uint8_t TankMaxHealth = 3; //Los impactos que aguanta un tanque, en este caso solo 3.
        inline constexpr float RespawnDelay = 2.0f; //Segundos que tarda en reaparecer un tanque después de caer.

        //Proyectiles:
        inline constexpr float ProjectileRadius = 6.0f; //Tamaño del proyectil (su radio en píxeles).
        inline constexpr float ProjectileSpeed = 420.0f; //Velocidad en píxeles por segundo.
        inline constexpr int ProjectileMaxBounces = 2; //Cuántos rebotes hace un proyectil antes de desaparecer (al tercer choque con pared se destruye).
        inline constexpr float ProjectileLifetime = 5.0f; //Segundos que dura un proyectil, por si se queda dando vueltas.
        inline constexpr int MaxProjectilesPerPlayer = 3; //Cuántos proyectiles puede tener un jugador en el aire a la vez.
        inline constexpr std::uint8_t ProjectileDamage = 1; //Vida que quita cada impacto.

        //Cadencia de disparo. El cliente espera un poco más que el servidor para que un disparo normal nunca se rechace porque el mensaje llegue unos milisegundos antes.
        inline constexpr float ClientFireCooldown = 0.5f;
        inline constexpr float ServerFireCooldown = 0.45f;

        //Puntuación y "rey de la arena":
        inline constexpr std::uint16_t HitPoints = 1; //Dar a un tanque normal.
        inline constexpr std::uint16_t KingHitPoints = 2; //Dar al rey (y le robas la corona).
        inline constexpr std::uint16_t TargetScore = 10; //Gana quien llegue antes.
        inline constexpr float RestartDelay = 5.0f; //Los segundos que hay entre el final y la revancha.

        //Validación del movimiento en el servidor (extra).
        //El servidor mira que cada ServerMove no avance más de lo que permite TankSpeed en el tiempo que ha pasado, así freno a un cliente trucado (speedhack).
        //MoveSpeedTolerance es un 25 % de margen para que un jugador normal, al que a veces le llegan los paquetes UDP juntos o tarde, nunca llegue al límite.
        inline constexpr float MoveSpeedTolerance = 1.25f;
        inline constexpr float MoveTimeMargin = 0.1f; //Segundos de margen para tolerar retrasos en los mensajes.

        //Después de reaparecer se ignoran los ServerMove viejos hasta que llega uno muy cerca del punto de aparición (así sé que el cliente ya recibió PlayerRespawn).
        //20 px = unos 3 envíos moviéndose a toda velocidad (de sobra para el primero tras reaparecer).
        inline constexpr float RespawnSyncRadius = 20.0f;

        //Red:
        //Los NetId de los tanques son los ids de conexión (1, 2, 3...). Las balas empiezan en 1000 para que no choquen (lo propone el enunciado).
        inline constexpr std::uint32_t FirstProjectileNetId = 1000;
        //Valor para "no hay rey" (ningún jugador tiene el id 0, el NetDriver cuenta las conexiones desde 1).
        inline constexpr std::uint32_t NoKing = 0;
    }
}
