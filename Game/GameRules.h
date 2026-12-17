#pragma once

#include <cstdint>

namespace Engine
{
    // =========================================================================================
    //  REGLAS DEL JUEGO "TANQUES REBOTE: EL REY DE LA ARENA"
    //
    //  Todas las constantes de gameplay en UN solo sitio (sin "numeros magicos" repartidos por
    //  el codigo). Las usan tanto el servidor como los clientes, asi que ambos programas juegan
    //  con los mismos valores. Si quieres equilibrar el juego, solo tocas este fichero.
    //
    //  "inline constexpr" (C++17): constante conocida al compilar que se puede definir en un .h
    //  sin que el enlazador se queje de definiciones duplicadas.
    // =========================================================================================
    namespace GameRules
    {
        // --- Tanques ------------------------------------------------------------------------
        inline constexpr float TankRadius = 22.0f;
        inline constexpr float TankSpeed = 200.0f;          // pixeles por segundo
        inline constexpr std::uint8_t TankMaxHealth = 3;    // impactos que aguanta un tanque
        inline constexpr float RespawnDelay = 2.0f;         // segundos fuera de juego tras caer

        // --- Proyectiles --------------------------------------------------------------------
        inline constexpr float ProjectileRadius = 6.0f;
        inline constexpr float ProjectileSpeed = 420.0f;    // pixeles por segundo
        inline constexpr int ProjectileMaxBounces = 2;      // al tercer choque con pared, desaparece
        inline constexpr float ProjectileLifetime = 5.0f;   // por si acaso queda dando vueltas
        inline constexpr int MaxProjectilesPerPlayer = 3;   // balas vivas a la vez por jugador
        inline constexpr std::uint8_t ProjectileDamage = 1; // vida que quita cada impacto

        // Cadencia de disparo. El cliente espera un poco MAS que el servidor: asi un disparo
        // legitimo nunca se rechaza por culpa de que el mensaje llegue unos milisegundos antes.
        inline constexpr float ClientFireCooldown = 0.5f;
        inline constexpr float ServerFireCooldown = 0.45f;

        // --- Puntuacion y "Rey de la Arena" -------------------------------------------------
        inline constexpr std::uint16_t HitPoints = 1;       // dar a un tanque normal
        inline constexpr std::uint16_t KingHitPoints = 2;   // dar al rey (y le robas la corona)
        inline constexpr std::uint16_t TargetScore = 10;    // gana quien llegue antes
        inline constexpr float RestartDelay = 5.0f;         // segundos entre el final y la revancha

        // --- Validacion del movimiento en el servidor (extra) -------------------------------
        // El servidor acepta como mucho: TankSpeed * (tiempo desde el ultimo ServerMove + margen)
        // * tolerancia. Los margenes absorben el "jitter" de UDP (paquetes que llegan juntos o
        // tarde): un jugador honrado nunca llega al limite; uno trucado (speedhack) si.
        inline constexpr float MoveSpeedTolerance = 1.25f;
        inline constexpr float MoveTimeMargin = 0.1f;       // segundos
        // Tras reaparecer, se ignoran los ServerMove viejos hasta que llegue uno MUY cerca del
        // punto de aparicion (prueba de que el cliente ya recibio PlayerRespawn). 20 px = unos
        // 3 envios moviendose a toda velocidad: de sobra para el primero tras reaparecer.
        inline constexpr float RespawnSyncRadius = 20.0f;

        // --- Red ----------------------------------------------------------------------------
        // Los NetId de los tanques son los ids de conexion (1, 2, 3...). Los proyectiles
        // empiezan en 1000 para que los dos rangos nunca choquen.
        inline constexpr std::uint32_t FirstProjectileNetId = 1000;

        // Valor especial de "no hay rey" (ningun jugador tiene el id 0).
        inline constexpr std::uint32_t NoKing = 0;
    }
}
