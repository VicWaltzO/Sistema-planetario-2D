// Prueba separada para la CRT de depuración de MSVC en Windows.
#include <crtdbg.h>

#define main entrada_del_programa
#include "../main.cpp"
#undef main

bool probarArreglo() {
    Simulador simulador;
    for (int cantidad = 2; cantidad <= MAX_PLANETAS; ++cantidad) {
        simulador.reiniciar(42, cantidad, Modelo::Completo);
        if (!simulador.avanzar() || simulador.cantidad() != cantidad) {
            return false;
        }
        for (int i = 0; i < cantidad; ++i) {
            if (simulador.planeta(i).id() != i + 1 || !simulador.planeta(i).activo()) {
                return false;
            }
        }
    }

    simulador.reiniciar(42, MAX_PLANETAS, Modelo::Completo);
    for (int paso = 0; paso < 24 * 365 * 12; ++paso) {
        if (!simulador.avanzar() || simulador.cantidad() != MAX_PLANETAS) {
            return false;
        }
    }
    for (int i = 0; i < simulador.cantidad(); ++i) {
        if (simulador.planeta(i).id() != i + 1 || !simulador.planeta(i).activo()) {
            return false;
        }
    }
    return true;
}

int main() {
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
    cout << "Arreglo verificado en reinicios y 12 anos simulados. Sin bloques residuales en la CRT.\n";
    return EXIT_SUCCESS;
}
