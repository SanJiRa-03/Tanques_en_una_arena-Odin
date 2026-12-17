#pragma once

#include <cstddef> // std::size_t
#include <cstdint>

namespace Engine
{
    // ---------------------------------------------------------------------------------------
    // PROTOCOLO DE RED DE ODIN
    //
    // Hay dos canales, cada uno para lo que mejor se le da (en Unreal tambien se mezclan
    // mensajes fiables y no fiables):
    //
    //   TCP (fiable, ordenado)  -> cosas que NO pueden perderse: "bienvenido", "aparece un actor",
    //                              "desaparece un actor". Si se perdiera un SpawnActor, ese jugador
    //                              seria invisible para siempre.
    //   UDP (rapido, sin garantias) -> cosas que se repiten constantemente: la posicion. Si se pierde
    //                              un paquete no pasa nada: 33 ms despues llega otro mas reciente.
    //
    // Todo mensaje empieza por 1 byte NetMessageType. Los numeros se escriben en little-endian.
    //
    //   Welcome       (TCP, S->C)  PlayerId:u32
    //   SpawnActor    (TCP, S->C)  NetId:u32, X:float, Y:float
    //   DestroyActor  (TCP, S->C)  NetId:u32
    //   ServerMove    (UDP, C->S)  Sequence:u32, X:float, Y:float
    //   WorldState    (UDP, S->C)  Count:u16, Count x { NetId:u32, X:float, Y:float }
	//   Fire		   (TCP, C->S)
	//   PlayerFired   (TCP, S->C)  PlayerId:u32
    //
    // Cada tipo de transporte "enmarca" distinto:
    //   TCP es un FLUJO de bytes sin fronteras (dos send() pueden llegar pegados, o uno partido),
    //     asi que cada mensaje lleva delante su longitud:  [Length:u16][Payload]
    //   UDP conserva las fronteras (un sendto = un recvfrom), no hace falta longitud. Pero lleva
    //     delante el id de quien lo envia:                 [SenderId:u32][Payload]
    // ---------------------------------------------------------------------------------------
    enum class NetMessageType : std::uint8_t
    {
        Welcome = 1,
        SpawnActor,
        DestroyActor,
        ServerMove,
        WorldState,
        Fire,
        PlayerFired
    };

    // Puerto por defecto del servidor (se usa tanto para TCP como para UDP).
    inline constexpr std::uint16_t DefaultServerPort = 7777;

    // Cuantas veces por segundo se replica el estado (en Unreal: NetUpdateFrequency).
    // 30 Hz = cada ~33 ms. Mucho menos que los 60 FPS del juego: ahorra ancho de banda.
    inline constexpr float NetUpdateFrequency = 30.0f;

    // Limites defensivos: lo que supere esto se descarta (un paquete corrupto o malicioso no
    // debe hacernos reservar memoria sin fin).
    inline constexpr std::size_t MaxUdpPacketSize = 1200; // Seguro para evitar fragmentacion IP en Internet.
    inline constexpr std::size_t MaxTcpPayloadSize = 4096;
}
