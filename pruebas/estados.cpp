// Comprueba el retiro de cuerpos y el cierre de los archivos.
#include <fstream>
#include <iostream>
#include <string>

#include "../simulador.hpp"

using namespace std;

bool contiene(const string& archivo, const string& texto) {
    ifstream entrada(archivo);
    string linea;
    while (getline(entrada, linea)) {
        if (linea.find(texto) != string::npos) return true;
    }
    return false;
}

int main() {
    ConfiguracionSistema configuracion;
    configuracion.masaEstrella = MASA_SOL;
    configuracion.semilla = 42;
    configuracion.cantidad = 2;
    configuracion.planetas[0] = {MASA_TIERRA, 16.0 * UA};
    configuracion.planetas[1] = {MASA_TIERRA, 17.0 * UA};

    Ejecucion ejecucion;
    if (!iniciarEjecucion(ejecucion, configuracion)) return 1;
    avanzarEjecucion(ejecucion);
    if (ejecucion.simulador.obtenerCantidad() != 0 || ejecucion.simulador.obtenerCantidadSalidas() != 2) return 2;
    finalizarEjecucion(ejecucion, "limite_de_pasos");
    if (ejecucion.datos.is_open() || ejecucion.bitacora.is_open()) return 3;
    if (!contiene("planetas_1.txt", "salida_del_dominio") ||
        !contiene("ejecucion_1.txt", "evento=salida_del_dominio") ||
        !contiene("ejecucion_1.txt", "fin=salida_del_dominio")) return 4;
    cout << "Retiro de cuerpos y cierre de archivos: correctos.\n";
    return 0;
}
