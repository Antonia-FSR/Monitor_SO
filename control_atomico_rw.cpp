// control_atomico_rw.cpp (R8, R9, R10)
#include "control_atomico_rw.h"
#include <thread>

// Lectora:
// Condiciones de entrada:
//   - no hay escritora activa
//   - no hay escritoras esperando (prioridad de escritores).
// El CAS cambia lectoras -> lectoras + 1 sobre el valor exacto que se evaluo y
// si otra hebra modifico la palabra, el CAS falla y se reevalua.
void ControlAtomicoRW::entrar_lectura()
{
    FallosAtomic *f = (id_hebra >= 0 && id_hebra < MAX_HEBRAS) ? &fallos[id_hebra].f : nullptr;
    FallosAtomic basura;  // por si id_hebra no fue asignado
    if (!f) f = &basura;

    for (;;) {
        std::uint64_t esperado = estado.load();
        if (esperado & ESC_ACTIVA) {
            // Si hubiera escritoras esperando entonces cuenta como 'ocupado' (R10).
            f->ocupado++;
            std::this_thread::yield();
            continue;
        }
        if (esperado & ESP_MASK) {
            f->esperando++;  // actuo la prioridad de escritores
            std::this_thread::yield();
            continue;
        }
        if (estado.compare_exchange_weak(esperado, esperado + 1)) {
            return;  // lectora admitida, entonces: lectoras activas++
        }
        f->cas++;  // otra hebra cambio la palabra o hubo un fallo espurio en compare_exchange_weak
    }
}

void ControlAtomicoRW::salir_lectura()
{
    estado.fetch_sub(1);  // lectoras activas--
}