// Verifica el arreglo dinámico del simulador y su liberación.
#include <cstdlib>
#include <iostream>
#include <new>

#include "../simulador.hpp"

using namespace std;

long long reservas = 0;
long long liberaciones = 0;

void* operator new[](size_t bytes) {
    void* memoria = malloc(bytes);
    if (memoria == nullptr) throw bad_alloc();
    ++reservas;
    return memoria;
}

void operator delete[](void* memoria) noexcept {
    ++liberaciones;
    free(memoria);
}

void operator delete[](void* memoria, size_t) noexcept {
    ++liberaciones;
    free(memoria);
}

bool probarArreglo() {
    Simulador simulador;
    ConfiguracionSistema configuracion;
    configuracion.masaEstrella = MASA_SOL;
    configuracion.semilla = 42;
    for (int i = 0; i < MAX_PLANETAS_MANUALES; ++i) {
        configuracion.planetas[i] = {MASA_TIERRA, (0.8 + i * 0.8) * UA};
    }
    for (int cantidad = 2; cantidad <= MAX_PLANETAS_MANUALES; ++cantidad) {
        configuracion.cantidad = cantidad;
        if (!simulador.reiniciar(configuracion)) return false;
        if (!simulador.avanzar() || simulador.obtenerCantidad() != cantidad) return false;
        for (int i = 0; i < cantidad; ++i) {
            if (simulador.obtenerPlaneta(i).obtenerId() != i + 1 || !simulador.obtenerPlaneta(i).estaActivo()) return false;
        }
    }
    configuracion.sistemaSolar = true;
    if (!simulador.reiniciar(configuracion)) return false;
    for (int paso = 0; paso < 243; ++paso) {
        if (!simulador.avanzar() || simulador.obtenerCantidad() != MAX_PLANETAS) return false;
    }
    return true;
}

int main() {
    const Vector2D inicio = {2.0 * LIMITE_PLANETAS, 0.0};
    const Vector2D fin = {-2.0 * LIMITE_PLANETAS, 0.0};
    if (distanciaMinima(inicio, fin) >= LIMITE_PLANETAS ||
        modulo(inicio) <= LIMITE_PLANETAS || modulo(fin) <= LIMITE_PLANETAS) {
        cerr << "No se detecto el cruce entre extremos separados.\n";
        return EXIT_FAILURE;
    }
    const long long antes = reservas - liberaciones;
    for (int i = 0; i < 100; ++i) {
        if (!probarArreglo()) return EXIT_FAILURE;
    }
    if (reservas - liberaciones != antes) {
        cerr << "El arreglo dinamico no fue liberado.\n";
        return EXIT_FAILURE;
    }
    cout << "100 ciclos de 2 a 5 planetas y Sistema Solar: reservas y liberaciones equilibradas.\n";
    return EXIT_SUCCESS;
}
