// control_atomico_rw.h  (R8, R9, R10)
// Prioridad de escritores (R4) con una única palabra atomica y CAS.
#pragma once
#include "comun.h"
#include <atomic>
#include <cstdint>

class ControlAtomicoRW : public ControlRW {
public:
    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;
    // TODO: forma de entregar FallosAtomic al main (acordar con integrante 1)
private:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

    // Formato de la palabra 'estado' (64 bits):
    // --------------------------------------------------------------------------------
    // | bits 63..48 | bits 47..32          | bits 31..17 | bit 16       | bits 15..0 |
    // | sin uso (0) | escritoras esperando | sin uso (0) | escritora    | lectoras   |
    // |             |                      |             | activa (0/1) | activas    |
    // --------------------------------------------------------------------------------
    // (Justificacion)
    // Cada campo esta separado de los demas por bits sin uso, asi que una
    // suma o resta de 1 en un campo nunca produce acarreo hacia otro.
    // Desbordamiento: con L + E <= 1000 (R1), hay como mucho 1000 lectoras
    // activas y 1000 escritoras esperando (1000 < 2^16), asi que
    // ningun campo de 16 bits se desborda. Los decrementos tampoco
    // subdesbordan: solo se resta lo que la misma hebra antes sumo
    static constexpr std::uint64_t LECT_MASK  = 0xFFFFull;      // bits 0..15
    static constexpr std::uint64_t ESC_ACTIVA = 1ull << 16;     // bit 16
    static constexpr int           ESP_SHIFT  = 32;
    static constexpr std::uint64_t ESP_UNIT   = 1ull << ESP_SHIFT;
    static constexpr std::uint64_t ESP_MASK   = 0xFFFFull << ESP_SHIFT;

    std::atomic<std::uint64_t> estado{0};
};