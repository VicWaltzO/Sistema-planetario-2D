#pragma once

#include <fstream>

inline constexpr double UA = 1.495978707e11;
inline constexpr double DIA = 86400.0;
inline constexpr double PASO = 3600.0;
inline constexpr double G = 6.67430e-11;
inline constexpr double MASA_SOL = 1.98847e30;
inline constexpr double MASA_TIERRA = 5.9722e24;
inline constexpr double LIMITE_ESTRELLA = 0.06 * UA;
inline constexpr double LIMITE_PLANETAS = 0.03 * UA;
inline constexpr double LIMITE_DOMINIO = 15.0 * UA;
inline constexpr double LIMITE_DOMINIO_SOLAR = 60.0 * UA;
inline constexpr int MAX_PLANETAS = 9;
inline constexpr int MAX_PLANETAS_MANUALES = 5;
inline constexpr int PASOS_POR_SEGUNDO_REAL = 240;
extern const char* const NOMBRES[];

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
    double masaEstrella = 0.0;  // kg
    int cantidad = 0;
    unsigned semilla = 0;
    bool sistemaSolar = false;
    PlanetaInicial planetas[MAX_PLANETAS];
};

struct CuerpoCeleste {
    int id = 0;
    const char* nombre = "";
    double masa = 0.0;
    Vector2D posicion;
    Vector2D velocidad;
    Vector2D aceleracion;
    bool activo = false;

    CuerpoCeleste() = default;
    CuerpoCeleste(int identificador, double masaKg, Vector2D pos, Vector2D vel,
                  const char* nombreVisible = nullptr);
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

    void reiniciar(const ConfiguracionSistema& configuracion);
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
    bool detenido() const { return encuentro_.detectado() || cantidad_ == 0; }
    const char* nombreCuerpo(int id) const;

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
};

// Reune la simulacion y sus dos archivos abiertos durante una ejecucion.
struct Ejecucion {
    Simulador simulador;
    std::fstream datos;
    std::fstream bitacora;
    long long ultimoPaso = -1;
};

void iniciarEjecucion(Ejecucion& ejecucion, const ConfiguracionSistema& configuracion);
bool avanzarEjecucion(Ejecucion& ejecucion);
void finalizarEjecucion(Ejecucion& ejecucion, const char* motivo);
