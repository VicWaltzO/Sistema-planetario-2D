// Comprueba salidas, motivos y cierre de archivos en una carpeta temporal.
#include <cmath>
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

    Ejecucion salida;
    if (!iniciarEjecucion(salida, configuracion)) return 1;
    avanzarEjecucion(salida);
    if (salida.simulador.cantidad() != 0 || salida.simulador.cantidadSalidas() != 2) return 2;
    if (!finalizarEjecucion(salida, "limite_de_pasos")) return 3;
    if (salida.datos.is_open() || salida.bitacora.is_open()) return 4;
    if (!contiene("planetas_1.txt", "salida_del_dominio") ||
        !contiene("ejecucion_1.txt", "evento=salida_del_dominio") ||
        !contiene("ejecucion_1.txt", "fin=salida_del_dominio")) return 5;

    // Cerramos el CSV para provocar un error de escritura controlado.
    Ejecucion escritura;
    if (!iniciarEjecucion(escritura, configuracion)) return 6;
    escritura.datos.close();
    avanzarEjecucion(escritura);
    if (!escritura.errorArchivo) return 7;
    if (finalizarEjecucion(escritura, "limite_de_pasos")) return 8;
    if (escritura.datos.is_open() || escritura.bitacora.is_open()) return 9;
    if (!contiene("ejecucion_2.txt", "fin=error_escritura")) return 10;

    // Una entrada extrema prueba que el integrador no publique un paso inválido.
    configuracion.planetas[0] = {HUGE_VAL, 1.0 * UA};
    configuracion.planetas[1] = {MASA_TIERRA, 2.0 * UA};
    Ejecucion numerica;
    if (!iniciarEjecucion(numerica, configuracion)) return 11;
    const Vector2D anterior = numerica.simulador.planeta(1).posicion();
    avanzarEjecucion(numerica);
    if (!numerica.simulador.errorNumerico() || numerica.simulador.pasos() != 0) return 12;
    const Vector2D posterior = numerica.simulador.planeta(1).posicion();
    if (anterior.x != posterior.x || anterior.y != posterior.y) return 13;
    if (!finalizarEjecucion(numerica, "limite_de_pasos")) return 14;
    if (!contiene("ejecucion_3.txt", "fin=error_numerico")) return 15;

    cout << "Salidas, error numerico, error de escritura y cierre: correctos.\n";
    return 0;
}
