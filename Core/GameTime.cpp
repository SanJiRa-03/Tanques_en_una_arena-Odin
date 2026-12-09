#include "Core/GameTime.h"

namespace Engine
{
    // Ambos instantes empiezan en "ahora". Orden de inicializacion = orden de DECLARACION en la
    // clase (StartTime antes que LastFrameTime), por eso LastFrameTime(StartTime) es valido.
    GameTime::GameTime()
        : StartTime(ClockType::now())
        , LastFrameTime(StartTime)
    {
    }

    void GameTime::Tick()
    {
        const ClockType::time_point Now = ClockType::now();

        // Restar dos time_point da una duracion. std::chrono::duration<float>(...) la expresa en
        // segundos como float, y .count() extrae el numero.
        DeltaTime = std::chrono::duration<float>(Now - LastFrameTime).count();
        LastFrameTime = Now;

        TotalSeconds = std::chrono::duration<double>(Now - StartTime).count();
        ++FrameCount; // Pre-incremento: suma 1 (mas eficiente que x++ con tipos complejos; igual aqui).
    }

    float GameTime::GetDeltaTime() const
    {
        return DeltaTime;
    }

    double GameTime::GetTotalSeconds() const
    {
        return TotalSeconds;
    }

    uint64_t GameTime::GetFrameCount() const
    {
        return FrameCount;
    }
}
