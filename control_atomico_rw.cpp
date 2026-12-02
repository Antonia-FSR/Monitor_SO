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

// Escritora:
// Condiciones de entrada: 
//   - no hay escritora activa
//   - no hay lectoras activas
// El CAS descuenta una esperando y marca escritora activa, ademas,
// se registra como esperando con fetch_add antes de reintentar,
// desde ese instante ninguna lectora nueva puede entrar
void ControlAtomicoRW::entrar_escritura()
{
    FallosAtomic *f = (id_hebra >= 0 && id_hebra < MAX_HEBRAS) ? &fallos[id_hebra].f : nullptr;
    FallosAtomic basura;
    if (!f) f = &basura;

    estado.fetch_add(ESP_UNIT);  // esperando++

    for (;;) {
        std::uint64_t esperado = estado.load();
        if ((esperado & ESC_ACTIVA) || (esperado & LECT_MASK) != 0) {
            f->ocupado++;
            std::this_thread::yield();
            continue;
        }
        std::uint64_t nuevo = (esperado - ESP_UNIT) | ESC_ACTIVA;
        if (estado.compare_exchange_weak(esperado, nuevo)) {
            return;  // escritora admitida, entonces: esperando-- y escritora activa = 1
        }
        f->cas++;  // otra hebra cambio la palabra o hubo un fallo espurio en compare_exchange_weak
    }
}

void ControlAtomicoRW::salir_escritura()
{
    estado.fetch_sub(ESC_ACTIVA);  // escritora activa = 0
}

FallosAtomic ControlAtomicoRW::obtener_fallos_totales() const
{
    FallosAtomic total;
    for (const Ranura &r : fallos) {
        total.ocupado   += r.f.ocupado;
        total.esperando += r.f.esperando;
        total.cas       += r.f.cas;
    }
    return total;
}