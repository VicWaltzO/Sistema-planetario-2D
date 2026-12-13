#ifndef SIMULADOR_HPP
#define SIMULADOR_HPP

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
private:
    int id;
    std::string nombre;
    double masa;
    Vector2D posicion;
    Vector2D velocidad;
    Vector2D aceleracion;
    bool activo;

public:
    CuerpoCeleste();
    CuerpoCeleste(int id, double masa, Vector2D posicion, Vector2D velocidad,
                  const std::string& nombre = "");
    int obtenerId() const {
        return id;
    }
    const std::string& obtenerNombre() const {
        return nombre;
    }
    double obtenerMasa() const {
        return masa;
    }
    Vector2D obtenerPosicion() const {
        return posicion;
    }
    Vector2D obtenerVelocidad() const {
        return velocidad;
    }
    Vector2D obtenerAceleracion() const {
        return aceleracion;
    }
    bool estaActivo() const {
        return activo;
    }
    void actualizarAceleracion(Vector2D aceleracion) {
        this->aceleracion = aceleracion;
    }
    void actualizarMovimiento(Vector2D posicion, Vector2D velocidad, Vector2D aceleracion);
    void desactivar() {
        activo = false;
    }
};

struct Encuentro {
    int id1 = 0;
    int id2 = 0;
    double distancia = 0.0;
    bool detectado() const {
        return id1 != 0;
    }
};

class Simulador {
private:
    void calcularAceleraciones(const Vector2D posiciones[], Vector2D aceleraciones[]) const;
    void actualizarAceleraciones();
    Encuentro detectarEncuentro(const Vector2D posiciones[]) const;
    void retirarFueraDelDominio();

    CuerpoCeleste* planetas;
    CuerpoCeleste estrella;
    CuerpoCeleste salidas[MAX_PLANETAS];
    int cantidad;
    int cantidadSalidas;
    unsigned semilla;
    bool sistemaSolar;
    long long pasos;
    Encuentro encuentro;

public:
    Simulador();
    ~Simulador();
    Simulador(const Simulador&) = delete;
    Simulador& operator=(const Simulador&) = delete;
    bool reiniciar(const ConfiguracionSistema& configuracion);
    bool avanzar();
    const CuerpoCeleste& obtenerEstrella() const {
        return estrella;
    }
    const CuerpoCeleste& obtenerPlaneta(int indice) const {
        return planetas[indice];
    }
    const CuerpoCeleste& obtenerSalida(int indice) const {
        return salidas[indice];
    }

    int obtenerCantidad() const {
        return cantidad;
    }
    int obtenerCantidadSalidas() const {
        return cantidadSalidas;
    }
    unsigned obtenerSemilla() const {
        return semilla;
    }
    bool esSistemaSolar() const {
        return sistemaSolar;
    }
    long long obtenerPasos() const {
        return pasos;
    }
    double obtenerTiempo() const {
        return pasos * PASO;
    }
    const Encuentro& obtenerEncuentro() const {
        return encuentro;
    }
    bool estaDetenido() const {
        return encuentro.detectado() || cantidad == 0;
    }
    std::string nombreCuerpo(int id) const;
};

struct Ejecucion {
    Simulador simulador;
    std::ofstream datos;
    std::ofstream bitacora;
    long long ultimoPaso = -1;
};

double modulo(Vector2D vector);
double distanciaMinima(Vector2D inicio, Vector2D fin);
bool iniciarEjecucion(Ejecucion& ejecucion, const ConfiguracionSistema& configuracion);
void avanzarEjecucion(Ejecucion& ejecucion);
void finalizarEjecucion(Ejecucion& ejecucion, const std::string& motivo);

#endif
