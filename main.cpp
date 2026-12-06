#include "exportacion.hpp"

#ifdef SIMULADOR_CON_SFML
#include "visualizacion.hpp"
#endif

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;

struct Opciones {
    unsigned semilla = static_cast<unsigned>(time(nullptr));
    unsigned pasos = 8760;
    bool sinGraficos = false;
    bool ayuda = false;
};

unsigned leerNatural(const string& texto) {
    if (texto.empty()) throw invalid_argument("Se esperaba un entero no negativo.");
    for (char caracter : texto) {
        if (caracter < '0' || caracter > '9') throw invalid_argument("Entero no valido: " + texto);
    }
    istringstream entrada(texto);
    unsigned numero;
    if (!(entrada >> numero) || !(entrada >> ws).eof()) {
        throw invalid_argument("Entero fuera de rango: " + texto);
    }
    return numero;
}

Opciones leerOpciones(int argc, char* argv[]) {
    Opciones opciones;
    bool pasosIndicados = false;
    for (int i = 1; i < argc; ++i) {
        const string argumento = argv[i];
        if (argumento == "--ayuda") opciones.ayuda = true;
        else if (argumento == "--sin-graficos") opciones.sinGraficos = true;
        else if (argumento == "--semilla" || argumento == "--pasos") {
            if (i + 1 == argc) throw invalid_argument("Falta el valor de " + argumento);
            const unsigned valor = leerNatural(argv[++i]);
            if (argumento == "--semilla") opciones.semilla = valor;
            else { opciones.pasos = valor; pasosIndicados = true; }
        } else throw invalid_argument("Opcion desconocida: " + argumento);
    }
    if (pasosIndicados && !opciones.sinGraficos) {
        throw invalid_argument("--pasos requiere --sin-graficos.");
    }
    return opciones;
}

bool leerNumero(const char* pregunta, double minimo, double maximo, double& valor) {
    string linea;
    while (true) {
        cout << pregunta;
        if (!getline(cin, linea)) return false;
        istringstream entrada(linea);
        if ((entrada >> valor) && (entrada >> ws).eof() && isfinite(valor)
            && valor >= minimo && valor <= maximo) return true;
        cout << "Valor invalido. Rango: " << minimo << " a " << maximo << ".\n";
    }
}

bool leerCantidad(int& cantidad) {
    string linea;
    while (true) {
        cout << "Cantidad de planetas (2 a 5): ";
        if (!getline(cin, linea)) return false;
        istringstream entrada(linea);
        if ((entrada >> cantidad) && (entrada >> ws).eof()
            && cantidad >= 2 && cantidad <= MAX_PLANETAS_MANUALES) return true;
        cout << "Ingrese un entero de 2 a 5.\n";
    }
}

bool configurarPlanetas(ConfiguracionSistema& configuracion) {
    double masaEstelar;
    if (!leerNumero("Masa de la estrella (UMS, 0.5 a 3): ", 0.5, 3.0, masaEstelar)) return false;
    configuracion.masaEstrella = masaEstelar * MASA_SOL;
    if (!leerCantidad(configuracion.cantidad)) return false;
    for (int i = 0; i < configuracion.cantidad; ++i) {
        while (true) {
            cout << "Planeta " << i + 1 << " (masa UMT y distancia UA): ";
            string linea;
            if (!getline(cin, linea)) return false;
            istringstream entrada(linea);
            double masa, radio;
            if ((entrada >> masa >> radio) && (entrada >> ws).eof()
                && isfinite(masa) && isfinite(radio)
                && masa >= 0.0 && masa <= 150.0 && radio >= 0.2 && radio <= 5.0) {
                configuracion.planetas[i] = {masa * MASA_TIERRA, radio * UA};
                break;
            }
            cout << "Ingrese dos numeros: masa entre 0 y 150 UMT, distancia entre 0.2 y 5 UA.\n";
        }
    }
    return true;
}

int leerMenu() {
    string linea;
    while (true) {
        cout << "\n1. Configurar sistema planetario\n"
                "2. Simular el Sistema Solar\n"
                "3. Salir\nOpcion: ";
        if (!getline(cin, linea)) return 3;
        if (linea == "1") return 1;
        if (linea == "2") return 2;
        if (linea == "3") return 3;
        cout << "Elija 1, 2 o 3.\n";
    }
}

void ejecutarSinGraficos(const ConfiguracionSistema& configuracion, unsigned limitePasos) {
    Ejecucion ejecucion;
    ejecucion.iniciar(configuracion);
    for (unsigned i = 0; i < limitePasos && !ejecucion.simulador().detenido(); ++i) {
        ejecucion.avanzar();
    }
    const Simulador& simulador = ejecucion.simulador();
    const char* motivo = "limite_de_pasos";
    if (simulador.encuentro().detectado()) motivo = "encuentro_cercano";
    else if (simulador.cantidad() == 0) motivo = "salida_del_dominio";
    ejecucion.finalizar(motivo);
    cout << "Fin: " << motivo << ". Pasos completados: " << simulador.pasos() << '\n';
}

int main(int argc, char* argv[]) {
    try {
        const Opciones opciones = leerOpciones(argc, argv);
        if (opciones.ayuda) {
            cout << "Uso: SimuladorGravitatorio [--semilla N] [--sin-graficos [--pasos N]]\n";
            return EXIT_SUCCESS;
        }
#ifndef SIMULADOR_CON_SFML
        if (!opciones.sinGraficos) throw invalid_argument("Esta compilacion requiere --sin-graficos.");
#endif
        while (true) {
            const int opcion = leerMenu();
            if (opcion == 3) break;
            ConfiguracionSistema configuracion;
            configuracion.semilla = opciones.semilla;
            if (opcion == 2) {
                configuracion.sistemaSolar = true;
                configuracion.masaEstrella = MASA_SOL;
                configuracion.cantidad = MAX_PLANETAS;
            } else if (!configurarPlanetas(configuracion)) break;

            if (opciones.sinGraficos) {
                ejecutarSinGraficos(configuracion, opciones.pasos);
                break;
            }
#ifdef SIMULADOR_CON_SFML
            if (!Visualizacion::ejecutar(configuracion)) break;
#endif
        }
    } catch (const exception& error) {
        cerr << "Error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
