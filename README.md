# Tanques Rebote: El Rey de la Arena

Juego multijugador cliente-servidor en 2D hecho con **Odin**, el mini-engine de la asignatura *Fundamentos de los Juegos Multijugador* (C++20, SFML 3, Winsock).

Tanques en una arena con dos giros:

- **Las balas rebotan** en las paredes (hasta 2 veces): puedes disparar a banda, y tu propia bala te puede dar al volver.
- **El Rey de la Arena**: quien va ganando lleva la corona. Darle al rey vale el doble y le robas la corona.

Gana quien llegue antes a 10 puntos. Cinco segundos después empieza la revancha automáticamente.

## Controles

| Tecla | Acción |
| --- | --- |
| WASD / flechas | Mover el tanque (el cañón apunta hacia donde te mueves) |
| Espacio | Disparar |

## Cómo ejecutarlo

1. Copia la carpeta `ThirdParty/` del proyecto base junto a `Odin.sln` (si no está).
2. Abre `Odin.sln` y compila **Debug Server** y **Debug Client** (x64).
3. Arranca primero el servidor y después dos o más clientes:
   - `OdinServer.exe [puerto]` (por defecto, 7777)
   - `OdinClient.exe [ip_del_servidor] [puerto]` (por defecto, `127.0.0.1 7777`)

## Diseño de red (resumen)

- **Autoridad del servidor:** valida los disparos (cadencia, munición, dirección) y el movimiento (velocidad máxima, paredes). Decide los rebotes, los impactos, la vida, los puntos, el rey, las reapariciones y el ganador.
- **TCP** para los eventos que no pueden perderse (`Fire`, `SpawnProjectile`, `HealthChanged`, `ScoreChanged`, `KingChanged`, `PlayerRespawn`, `MatchOver`, `MatchRestart`). **UDP** para las posiciones (`ServerMove`, `WorldState`).
- **Entrada tardía:** el servidor envía el estado completo de la partida. **Desconexión:** el tanque y sus balas desaparecen, y la corona pasa al que más puntos tenga.

## Estructura

- `Actors/`: `Tank`, `Projectile`, `Arena`, `Wall`, `TankTurret`, `HealthBar`, `Crown`, `Hud`…
- `Components/`: `ColliderComponent`, `HealthComponent`, `ReplicatedMovementComponent`, `ProjectileMovementComponent`, `TextRenderComponent`…
- `Core/`: el engine (`GameMode` con las reglas, `NetDriver`, protocolo, colisiones).
- `Game/GameRules.h`: todas las constantes del juego.
- `Assets/`: fuente del HUD (Liberation Sans Narrow, con su licencia).

Los cambios hechos sobre ficheros del proyecto base están marcados en el código con el comentario `[CAMBIO TANQUES]`, y los ficheros nuevos lo llevan en la descripción de su clase.
