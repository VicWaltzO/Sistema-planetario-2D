// Prueba separada para la CRT de depuración de MSVC en Windows.
#include <crtdbg.h>
#include <cstdlib>
#include <iostream>

#include "../simulador.hpp"

using namespace std;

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
        simulador.reiniciar(configuracion);
        if (!simulador.avanzar() || simulador.cantidad() != cantidad) {
            return false;
        }
        for (int i = 0; i < cantidad; ++i) {
            if (simulador.planeta(i).id != i + 1 || !simulador.planeta(i).activo) {
                return false;
            }
        }
    }

    configuracion.sistemaSolar = true;
    simulador.reiniciar(configuracion);
    for (int paso = 0; paso < 243; ++paso) {
        if (!simulador.avanzar() || simulador.cantidad() != MAX_PLANETAS) {
            return false;
        }
    }
    for (int i = 0; i < simulador.cantidad(); ++i) {
        if (simulador.planeta(i).id != i + 1 || !simulador.planeta(i).activo) {
            return false;
        }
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
    _CrtMemState antes{}, despues{}, diferencia{};
    _CrtMemCheckpoint(&antes);
    const bool arregloValido = probarArreglo();
    _CrtMemCheckpoint(&despues);
    if (_CrtMemDifference(&diferencia, &antes, &despues)) {
        _CrtMemDumpStatistics(&diferencia);
        cerr << "Quedaron bloques activos en la CRT de depuracion.\n";
        return EXIT_FAILURE;
    }
    if (!arregloValido) {
        cerr << "Fallo la comprobacion del arreglo durante la simulacion.\n";
        return EXIT_FAILURE;
    }
    cout << "Arreglo verificado con 2 a 5 planetas y con el Sistema Solar. Sin bloques residuales en la CRT.\n";
    return EXIT_SUCCESS;
}
