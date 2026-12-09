#pragma once

#include <chrono>  // std::chrono: libreria estandar de tiempo (relojes, duraciones).
#include <cstdint> // uint64_t: entero sin signo de EXACTAMENTE 64 bits.

namespace Engine
{
    // Lleva la cuenta del tiempo del motor: DeltaTime del frame actual, tiempo
    // total transcurrido desde el arranque y numero de frames procesados.
    // Kernel::Run llama a Tick() una unica vez al principio de cada frame.
    //
    // Es una clase sencilla "de valor": sin destructor, sin copia borrada y
    // sin virtual. Sus miembros (numeros y puntos en el tiempo) se copian y se limpian solos.
    class GameTime
    {
    public:
        GameTime();

        void Tick();

        // Getters const que devuelven numeros POR VALOR: copiar un float/double es tan barato
        // como devolver una referencia (las referencias se reservan para objetos grandes).
        float GetDeltaTime() const;
        double GetTotalSeconds() const;
        uint64_t GetFrameCount() const;

    private:
        // "using" crea un alias de tipo: ClockType es otro nombre (mas corto) para el reloj de alta
        // resolucion. Si queremos cambiar de reloj, se cambia solo esta linea.
        using ClockType = std::chrono::high_resolution_clock;

        // time_point = un instante concreto medido por ese reloj.
        ClockType::time_point StartTime;
        ClockType::time_point LastFrameTime;

        // float basta para el delta de un frame (valores pequenos). El total usa double: al
        // acumular durante minutos/horas, un float perderia precision.
        float DeltaTime = 0.0f;
        double TotalSeconds = 0.0;
        uint64_t FrameCount = 0;
    };
}
