#pragma once

#include <condition_variable> // std::condition_variable_any
#include <deque>
#include <mutex>   // std::mutex, std::lock_guard, std::unique_lock
#include <stop_token>
#include <utility>

namespace Engine
{
    // Cola segura entre hilos (multi-productor / multi-consumidor).
    //
    // EL PROBLEMA: si dos hilos tocan un std::deque a la vez (uno hace push, otro pop) la
    // estructura se corrompe ("data race"). EL REMEDIO: un std::mutex (exclusion mutua) que solo
    // deja pasar a UN hilo cada vez por las zonas criticas.
    //
    // En el motor hay dos colas de este tipo, una por sentido:
    //   hilos de red   --IncomingQueue-->  hilo principal  (eventos recibidos)
    //   hilo principal --OutgoingQueue-->  hilo de envio   (mensajes a enviar)
    //
    // Es una plantilla (template) para valer con cualquier tipo T; por eso vive entera en el .h.
    template <typename T>
    class ConcurrentQueue
    {
    public:
        // Anade un elemento al final. Nunca bloquea (la cola crece sin limite).
        void Push(T Item)
        {
            {
                // lock_guard (RAII): bloquea el mutex al crearse y lo libera al salir de las llaves,
                // aunque haya una excepcion. Nunca se llama a lock()/unlock() a mano.
                std::lock_guard<std::mutex> Lock(Mutex);
                Items.push_back(std::move(Item));
            }
            // Fuera del lock a proposito: el hilo despertado no tropieza con un mutex todavia cogido.
            ItemAvailable.notify_one();
        }

        // Saca el primer elemento SI hay. Devuelve false inmediatamente si esta vacia.
        // Es lo que usa el hilo PRINCIPAL: jamas debe quedarse esperando (congelaria el juego).
        bool TryPop(T& OutItem)
        {
            std::lock_guard<std::mutex> Lock(Mutex);
            if (Items.empty())
            {
                return false;
            }

            OutItem = std::move(Items.front());
            Items.pop_front();
            return true;
        }

        // Saca el primer elemento ESPERANDO (dormido, sin gastar CPU) hasta que haya uno o hasta que
        // se pida parar el hilo. Devuelve false si se pidio parar. Es lo que usa el hilo de ENVIO,
        // que no tiene nada mejor que hacer mientras no haya mensajes.
        bool WaitPop(T& OutItem, std::stop_token StopToken)
        {
            // unique_lock (no lock_guard): la espera necesita poder soltar y retomar el mutex.
            std::unique_lock<std::mutex> Lock(Mutex);

            // wait: duerme liberando el mutex; al despertar lo recupera y vuelve a comprobar la
            // condicion (la lambda), porque un despertar puede ser falso ("spurious wakeup").
            // El StopToken permite que request_stop() despierte esta espera para terminar el hilo.
            if (!ItemAvailable.wait(Lock, StopToken, [this]() { return !Items.empty(); }))
            {
                return false;
            }

            OutItem = std::move(Items.front());
            Items.pop_front();
            return true;
        }

    private:
        std::mutex Mutex;

        // condition_variable_any (y no condition_variable): es la que entiende de stop_token.
        std::condition_variable_any ItemAvailable;

        std::deque<T> Items;
    };
}
