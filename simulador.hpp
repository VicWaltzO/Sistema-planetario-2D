#pragma once

#include <fstream>
#include <string>

const double UA = 1.495978707e11;
const double DIA = 86400.0;
const double PASO = 3600.0;
const double G = 6.67430e-11;
const double MASA_SOL = 1.98847e30;
const double MASA_TIERRA = 5.9722e24;
const double LIMITE_ESTRELLA = 0.06 * UA;
const double LIMITE_PLANETAS = 0.03 * UA;
const double LIMITE_DOMINIO = 15.0 * UA;
const double LIMITE_DOMINIO_SOLAR = 60.0 * UA;
const int MAX_PLANETAS = 9;
const int MAX_PLANETAS_MANUALES = 5;
const int PASOS_POR_SEGUNDO_REAL = 240;

struct Vector2D {
    double x = 0.0;
    double y = 0.0;
};
double modulo(Vector2D vector);
double distanciaMinima(Vector2D inicio, Vector2D fin);

struct PlanetaInicial {
    double masa = 0.0;       // kg
    double distancia = 0.0;  // m
};

struct ConfiguracionSistema {
    double masaEstrella = 0.0;
    int cantidad = 0;
    unsigned semilla = 0;
    bool sistemaSolar = false;
    PlanetaInicial planetas[MAX_PLANETAS];
};

class CuerpoCeleste {
public:
    CuerpoCeleste() = default;
    CuerpoCeleste(int id, double masa, Vector2D posicion, Vector2D velocidad,
                  const std::string& nombre = "");
    int id() const { return id_; }
    const std::string& nombre() const { return nombre_; }
    double masa() const { return masa_; }
    Vector2D posicion() const { return posicion_; }
    Vector2D velocidad() const { return velocidad_; }
    Vector2D aceleracion() const { return aceleracion_; }
    bool activo() const { return activo_; }
    void actualizarAceleracion(Vector2D aceleracion) { aceleracion_ = aceleracion; }
    void actualizarMovimiento(Vector2D posicion, Vector2D velocidad, Vector2D aceleracion);
    void desactivar() { activo_ = false; }

private:
    int id_ = 0;
    std::string nombre_;
    double masa_ = 0.0;
    Vector2D posicion_;
    Vector2D velocidad_;
    Vector2D aceleracion_;
    bool activo_ = false;
};

struct Encuentro {
    int id1 = 0;
    int id2 = 0;
    double distancia = 0.0;
    bool detectado() const { return id1 != 0; }
};

class Simulador {
public:
    Simulador();
    ~Simulador();
    Simulador(const Simulador&) = delete;
    Simulador& operator=(const Simulador&) = delete;
    bool reiniciar(const ConfiguracionSistema& configuracion);
    bool avanzar();
    const CuerpoCeleste& estrella() const { return estrella_; }
    const CuerpoCeleste& planeta(int i) const { return planetas_[i]; }
    const CuerpoCeleste& salida(int i) const { return salidas_[i]; }
    int cantidad() const { return cantidad_; }
    int cantidadSalidas() const { return cantidadSalidas_; }
    unsigned semilla() const { return semilla_; }
    bool sistemaSolar() const { return sistemaSolar_; }
    long long pasos() const { return pasos_; }
    double tiempo() const { return pasos_ * PASO; }
    const Encuentro& encuentro() const { return encuentro_; }
    bool errorNumerico() const { return errorNumerico_; }
    bool detenido() const { return errorNumerico_ || encuentro_.detectado() || cantidad_ == 0; }
    std::string nombreCuerpo(int id) const;

private:
    void calcularAceleraciones(const Vector2D posiciones[], Vector2D aceleraciones[]) const;
    void actualizarAceleraciones();
    Encuentro detectarEncuentro(const Vector2D posiciones[]) const;
    void retirarFueraDelDominio();
    CuerpoCeleste* const planetas_;
    CuerpoCeleste estrella_;
    CuerpoCeleste salidas_[MAX_PLANETAS];
    int cantidad_ = 0;
    int cantidadSalidas_ = 0;
    unsigned semilla_ = 0;
    bool sistemaSolar_ = false;
    long long pasos_ = 0;
    Encuentro encuentro_;
    bool errorNumerico_ = false;
};

struct Ejecucion {
    Simulador simulador;
    std::ofstream datos;
    std::ofstream bitacora;
    long long ultimoPaso = -1;
    bool errorArchivo = false;
};

bool iniciarEjecucion(Ejecucion& ejecucion, const ConfiguracionSistema& configuracion);
void avanzarEjecucion(Ejecucion& ejecucion);
bool finalizarEjecucion(Ejecucion& ejecucion, const std::string& motivo);
