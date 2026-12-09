#include "Core/Net/NetBuffer.h"

#include <bit>     // std::bit_cast
#include <utility> // std::move

namespace Engine
{
    void NetWriter::WriteU8(std::uint8_t Value)
    {
        Bytes.push_back(Value);
    }

    void NetWriter::WriteU16(std::uint16_t Value)
    {
        // Little-endian: primero el byte MENOS significativo. ">> 8" desplaza 8 bits a la derecha
        // para quedarse con el byte alto.
        Bytes.push_back(static_cast<std::uint8_t>(Value & 0xFF));
        Bytes.push_back(static_cast<std::uint8_t>(Value >> 8));
    }

    void NetWriter::WriteU32(std::uint32_t Value)
    {
        Bytes.push_back(static_cast<std::uint8_t>(Value & 0xFF));
        Bytes.push_back(static_cast<std::uint8_t>((Value >> 8) & 0xFF));
        Bytes.push_back(static_cast<std::uint8_t>((Value >> 16) & 0xFF));
        Bytes.push_back(static_cast<std::uint8_t>((Value >> 24) & 0xFF));
    }

    void NetWriter::WriteFloat(float Value)
    {
        // bit_cast (C++20) reinterpreta los 32 bits del float como un uint32 SIN cambiar el valor
        // (no es una conversion numerica: 1.5f no pasa a ser 1). Es la forma segura de hacerlo;
        // el clasico "*(uint32_t*)&Value" es comportamiento indefinido.
        WriteU32(std::bit_cast<std::uint32_t>(Value));
    }

    ByteBuffer NetWriter::Take()
    {
        return std::move(Bytes);
    }

    NetReader::NetReader(const ByteBuffer& InBytes)
        : Bytes(InBytes)
    {
    }

    bool NetReader::HasBytes(std::size_t Count) const
    {
        return Bytes.size() - Offset >= Count;
    }

    bool NetReader::ReadU8(std::uint8_t& OutValue)
    {
        if (!HasBytes(1))
        {
            return false;
        }

        OutValue = Bytes[Offset++];
        return true;
    }

    bool NetReader::ReadU16(std::uint16_t& OutValue)
    {
        if (!HasBytes(2))
        {
            return false;
        }

        OutValue = static_cast<std::uint16_t>(Bytes[Offset] | (Bytes[Offset + 1] << 8));
        Offset += 2;
        return true;
    }

    bool NetReader::ReadU32(std::uint32_t& OutValue)
    {
        if (!HasBytes(4))
        {
            return false;
        }

        OutValue = static_cast<std::uint32_t>(Bytes[Offset])
            | (static_cast<std::uint32_t>(Bytes[Offset + 1]) << 8)
            | (static_cast<std::uint32_t>(Bytes[Offset + 2]) << 16)
            | (static_cast<std::uint32_t>(Bytes[Offset + 3]) << 24);
        Offset += 4;
        return true;
    }

    bool NetReader::ReadFloat(float& OutValue)
    {
        std::uint32_t Bits = 0;
        if (!ReadU32(Bits))
        {
            return false;
        }

        OutValue = std::bit_cast<float>(Bits);
        return true;
    }
}
