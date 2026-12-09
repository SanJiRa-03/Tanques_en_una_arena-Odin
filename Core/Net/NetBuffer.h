#pragma once

#include "Core/Net/NetTypes.h"

namespace Engine
{
    // Escribe valores a un ByteBuffer byte a byte, SIEMPRE en little-endian.
    // Por que no copiar el struct tal cual (memcpy)? Porque el layout en memoria depende del
    // compilador (relleno/padding) y de la CPU (endianness). Escribir campo a campo con un orden
    // definido es lo que hace cualquier protocolo de red serio.
    class NetWriter
    {
    public:
        void WriteU8(std::uint8_t Value);
        void WriteU16(std::uint16_t Value);
        void WriteU32(std::uint32_t Value);
        void WriteFloat(float Value);

        // Entrega el buffer ya escrito. El MOVE evita copiar los bytes: tras llamarlo, el
        // writer queda vacio (por eso se llama "Take": "tomar", no "Get").
        ByteBuffer Take();

    private:
        ByteBuffer Bytes;
    };

    // Lee valores de un ByteBuffer con comprobacion de limites: lo que llega por red NO es de fiar
    // (puede venir truncado o malformado). Cada lectura devuelve false si faltan bytes, y el
    // valor leido sale por el parametro "Out" (referencia no const que se rellena).
    class NetReader
    {
    public:
        // No copia el buffer: guarda una REFERENCIA. El ByteBuffer debe vivir mas que el reader.
        explicit NetReader(const ByteBuffer& InBytes);

        bool ReadU8(std::uint8_t& OutValue);
        bool ReadU16(std::uint16_t& OutValue);
        bool ReadU32(std::uint32_t& OutValue);
        bool ReadFloat(float& OutValue);

    private:
        bool HasBytes(std::size_t Count) const;

        const ByteBuffer& Bytes;
        std::size_t Offset = 0;
    };
}
