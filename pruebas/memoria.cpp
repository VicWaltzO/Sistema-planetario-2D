// Prueba separada para la CRT de depuración de MSVC en Windows.
#include <crtdbg.h>

#define main entrada_del_programa
#include "../main.cpp"
#undef main

bool probarArreglo() {
    Simulador simulador;
    ConfiguracionSistema configuracion;
    configuracion.masaEstrella = MASA_SOL;
    configuracion.semilla = 42;
    for (int i = 0; i < MAX_PLANETAS; ++i) {
        configuracion.planetas[i] = {MASA_TIERRA, (0.8 + i * 0.8) * UA};
    }
    for (int cantidad = 0; cantidad <= MAX_PLANETAS; ++cantidad) {
        configuracion.cantidad = cantidad;
        simulador.reiniciar(configuracion);
        if (simulador.avanzar() != (cantidad > 0) || simulador.cantidad() != cantidad) {
            return false;
        }
        for (int i = 0; i < cantidad; ++i) {
            if (simulador.planeta(i).id() != i + 1 || !simulador.planeta(i).activo()) {
                return false;
            }
        }
    }

    configuracion.sistemaSolar = true;
    simulador.reiniciar(configuracion);
    for (int paso = 0; paso < 243; ++paso) {
        if (!simulador.avanzar() || simulador.cantidad() != CANTIDAD_SOLAR) {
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
    cout << "Arreglo verificado con 0 a 10 planetas y con el Sistema Solar. Sin bloques residuales en la CRT.\n";
    return EXIT_SUCCESS;
}
