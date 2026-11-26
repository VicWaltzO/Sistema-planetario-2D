#pragma once

#include <filesystem>
#include <fstream>

inline constexpr double UA = 1.495978707e11;
inline constexpr double DIA = 86400.0;
inline constexpr double PASO = 3600.0;
inline constexpr int MAX_PLANETAS = 5;
inline constexpr int PASOS_POR_SEGUNDO_REAL = 240;
extern const char* const NOMBRES[];

struct Vector2D {
    double x = 0.0;
    double y = 0.0;
};

enum class Categoria { Estrella, Terrestre, GiganteGaseoso };
enum class Modelo { Completo, Simplificado };

const char* nombreModelo(Modelo modelo);

class CuerpoCeleste {
public:
    CuerpoCeleste() = default;
    CuerpoCeleste(int id, Categoria categoria, double masa, Vector2D posicion, Vector2D velocidad)
        : id_(id), nombre_(NOMBRES[id]), categoria_(categoria), masa_(masa),
          posicion_(posicion), velocidad_(velocidad), activo_(true) {}

    int id() const { return id_; }
    const char* nombre() const { return nombre_; }
    Categoria categoria() const { return categoria_; }
    double masa() const { return masa_; }
    Vector2D posicion() const { return posicion_; }
    Vector2D velocidad() const { return velocidad_; }
    Vector2D aceleracion() const { return aceleracion_; }
    bool activo() const { return activo_; }

    void actualizarPosicion(Vector2D posicion) { posicion_ = posicion; }
    void actualizarVelocidad(Vector2D velocidad) { velocidad_ = velocidad; }
    void actualizarAceleracion(Vector2D aceleracion) { aceleracion_ = aceleracion; }
    void desactivar() { activo_ = false; }

private:
    int id_ = 0;
    const char* nombre_ = "";
    Categoria categoria_ = Categoria::Estrella;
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
    double fraccionCruce = 0.0;
    double fraccionMinima = 0.0;

    bool detectado() const { return id1 != 0; }
};

// =====================================================
// SIMULADOR: GRAVEDAD, VELOCITY VERLET Y CONTROL DE CUERPOS
// =====================================================

class Simulador {
public:
    Simulador() : planetas_(new CuerpoCeleste[MAX_PLANETAS]) {}
    ~Simulador() { delete[] planetas_; }
    Simulador(const Simulador&) = delete;
    Simulador& operator=(const Simulador&) = delete;

    void reiniciar(unsigned semilla, int cantidad, Modelo modelo);
    bool avanzar();

    const CuerpoCeleste& estrella() const { return estrella_; }
    const CuerpoCeleste& planeta(int indice) const { return planetas_[indice]; }
    const CuerpoCeleste& salida(int indice) const { return salidas_[indice]; }
    int cantidad() const { return cantidad_; }
    int cantidadSalidas() const { return cantidadSalidas_; }
    unsigned semilla() const { return semilla_; }
    Modelo modelo() const { return modelo_; }
    long long pasos() const { return pasos_; }
    double tiempo() const { return static_cast<double>(pasos_) * PASO; }
    const Encuentro& encuentro() const { return encuentro_; }
    bool detenido() const { return encuentro_.detectado() || cantidad_ == 0; }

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
    Modelo modelo_ = Modelo::Completo;
    long long pasos_ = 0;
    Encuentro encuentro_;
};

class Exportacion {
public:
    void iniciar(const Simulador& simulador);
    void guardarEstado(const Simulador& simulador);
    void registrarSalida(const CuerpoCeleste& cuerpo, long long paso);
    void registrarEncuentro(const Simulador& simulador);
    void finalizar(const Simulador& simulador, const char* motivo);

private:
    void guardarCuerpo(const CuerpoCeleste& cuerpo, long long paso);

    std::filesystem::path carpeta_;
    std::ofstream datos_;
    std::ofstream bitacora_;
    long long ultimoPaso_ = -1;
};

class Ejecucion {
public:
    void iniciar(unsigned semilla, int cantidad, Modelo modelo);
    bool avanzar();
    void finalizar(const char* motivo);
    const Simulador& simulador() const { return simulador_; }

private:
    Simulador simulador_;
    Exportacion exportacion_;
};
