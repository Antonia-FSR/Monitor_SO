// traza_demo.cpp - Programa de prueba (ejecutable aparte, con su propio main).
// Fuerza un entrelazamiento por politica para mostrar su regla de prioridad en la
// traza de admision y la verifica. Las pausas (sleep_for) solo ordenan la llegada
// de las hebras en este programa de prueba; el monitor no las usa.
//
// Compilar:  g++ -std=c++17 -O2 -pthread traza_demo.cpp monitor_rw.cpp verificador.cpp -o traza_demo
// Ejecutar:  ./traza_demo
#include "comun.h"
#include "monitor_rw.h"
#include "verificador.h"
#include <chrono>
#include <functional>
#include <iostream>
#include <thread>
#include <vector>

thread_local int id_hebra = -1;

using ms = std::chrono::milliseconds;
static void pausa(int t) { std::this_thread::sleep_for(ms(t)); }

// Hebra que llega en 'llega_ms', usa el recurso 'dentro_ms' y sale.
static std::thread hebra(MonitorRW& m, int id, bool lectora, int llega_ms, int dentro_ms) {
    return std::thread([&m, id, lectora, llega_ms, dentro_ms] {
        id_hebra = id;
        pausa(llega_ms);
        if (lectora) { m.entrar_lectura(); pausa(dentro_ms); m.salir_lectura(); }
        else         { m.entrar_escritura(); pausa(dentro_ms); m.salir_escritura(); }
    });
}

static void imprimir(const char* titulo, MonitorRW& m, Politica p) {
    auto t = m.obtener_traza();
    auto r = verificar_traza(t, p);
    std::cout << "== " << titulo << " ==\n";
    for (size_t i = 0; i < t.size(); ++i) {
        const auto& a = t[i];
        std::cout << i << "\t" << (a.tipo == Tipo::Lectora ? "Lectora " : "Escritora ") << a.hebra << "\t"
                  << (a.accion == Accion::Pide ? "Pide" : a.accion == Accion::Entra ? "Entra" : "Sale")
                  << "\t" << a.turno << "\n";
    }
    std::cout << "politica_ok=" << (r.politica_ok ? "SI" : "NO") << " evidencia=" << r.evidencia << "\n\n";
}

int main() {
    {   // Lectores: una lectora que pide con una escritora esperando entra sin esperar.
        MonitorRW m(Politica::Lectores);
        std::vector<std::thread> h;
        h.push_back(hebra(m, 0, true, 0, 300));    // lectora 0 dentro desde el inicio
        h.push_back(hebra(m, 10, false, 80, 50));  // escritora 10 pide y espera
        h.push_back(hebra(m, 1, true, 160, 50));   // lectora 1 pide con la escritora esperando
        for (auto& x : h) x.join();
        imprimir("Lectores", m, Politica::Lectores);
    }
    {   // Escritores: una lectora que pide con una escritora esperando entra despues de ella.
        MonitorRW m(Politica::Escritores);
        std::vector<std::thread> h;
        h.push_back(hebra(m, 0, true, 0, 300));    // lectora 0 dentro desde el inicio
        h.push_back(hebra(m, 10, false, 80, 50));  // escritora 10 pide y espera
        h.push_back(hebra(m, 1, true, 160, 50));   // lectora 1 pide con la escritora esperando
        for (auto& x : h) x.join();
        imprimir("Escritores", m, Politica::Escritores);
    }
    {   // FIFO: lectoras consecutivas entran juntas; la lectora que llega despues de una escritora espera.
        MonitorRW m(Politica::Fifo);
        std::vector<std::thread> h;
        h.push_back(hebra(m, 0, true, 0, 300));    // turno 0
        h.push_back(hebra(m, 1, true, 60, 200));   // turno 1: entra junto con la lectora 0
        h.push_back(hebra(m, 10, false, 120, 50)); // turno 2: espera a las lectoras anteriores
        h.push_back(hebra(m, 2, true, 180, 50));   // turno 3: espera detras de la escritora
        for (auto& x : h) x.join();
        imprimir("FIFO", m, Politica::Fifo);
    }
}