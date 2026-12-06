// =====================================================
// BIBLIOTECAS Y CONSTANTES
// =====================================================

#include "simulador.hpp"

#ifdef SIMULADOR_CON_SFML
#include "visualizacion.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <poll.h>
#include <unistd.h>
#endif
#endif

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <numeric>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>


using namespace std;
namespace fs = filesystem;

const double G = 6.67430e-11;
const double MASA_SOL = 1.98847e30;
const double MASA_TIERRA = 5.9722e24;
const double LIMITE_MASA_PLANETA_UMT = 400.0;
const double PI = 3.141592653589793;
const double LIMITE_ESTRELLA_UA = 0.001;
const double LIMITE_ESTRELLA = LIMITE_ESTRELLA_UA * UA;
const double LIMITE_PLANETAS = 0.03 * UA;
const double LIMITE_DOMINIO_UA = 15.0;
const double LIMITE_DOMINIO = LIMITE_DOMINIO_UA * UA;
const double LIMITE_DOMINIO_SOLAR = 60.0 * UA;
const char EPOCA_SOLAR[] = "2026-12-03 00:00 TDB";
const int PASOS_ENTRE_REGISTROS = 120;
const char* const NOMBRES[] = {
    "Sol", "Planeta 1", "Planeta 2", "Planeta 3", "Planeta 4", "Planeta 5",
    "Planeta 6", "Planeta 7", "Planeta 8", "Planeta 9", "Planeta 10"
};

// =====================================================
// OPERACIONES VECTORIALES
// =====================================================

Vector2D operator+(Vector2D a, Vector2D b) { return {a.x + b.x, a.y + b.y}; }
Vector2D operator-(Vector2D a, Vector2D b) { return {a.x - b.x, a.y - b.y}; }
Vector2D operator*(Vector2D v, double escala) { return {v.x * escala, v.y * escala}; }
double productoPunto(Vector2D a, Vector2D b) { return a.x * b.x + a.y * b.y; }
double modulo(Vector2D v) { return sqrt(productoPunto(v, v)); }

// =====================================================
// CUERPO CELESTE E INCIDENTES
// =====================================================

// Interpola la separación relativa entre los extremos del paso.
bool cruceUmbral(double x, double y, double finX, double finY, double limite,
                 double& cruce, double& minima, double& fraccionMinima) {
    const double dx = finX - x;
    const double dy = finY - y;
    const double a = dx * dx + dy * dy;
    const double b = x * dx + y * dy;
    const double c = x * x + y * y - limite * limite;
    fraccionMinima = a > 0.0 ? clamp(-b / a, 0.0, 1.0) : 0.0;
    minima = hypot(x + dx * fraccionMinima, y + dy * fraccionMinima);
    if (c < 0.0) {
        cruce = 0.0;
        return true;
    }
    if (minima >= limite || a == 0.0) return false;
    cruce = c / (-b + sqrt(max(0.0, b * b - a * c)));
    return true;
}

void considerarEncuentro(Encuentro& primero, int id1, int id2, double x, double y,
                        double finX, double finY, double limite) {
    double cruce, minima, fraccionMinima;
    if (cruceUmbral(x, y, finX, finY, limite, cruce, minima, fraccionMinima)
        && (primero.id1 == 0 || cruce < primero.fraccionCruce)) {
        primero = {id1, id2, minima, cruce, fraccionMinima};
    }
}

Encuentro Simulador::detectarEncuentro(const Vector2D posiciones[]) const {
    Encuentro primero{};
    for (int i = 0; i < cantidad_; ++i) {
        const Vector2D p = planetas_[i].posicion();
        const Vector2D fin = posiciones[i];
        considerarEncuentro(primero, planetas_[i].id(), estrella_.id(), p.x, p.y, fin.x, fin.y, LIMITE_ESTRELLA);
        for (int j = i + 1; j < cantidad_; ++j) {
            const Vector2D inicioRelativo = p - planetas_[j].posicion();
            const Vector2D finRelativo = fin - posiciones[j];
            considerarEncuentro(primero, planetas_[i].id(), planetas_[j].id(),
                                inicioRelativo.x, inicioRelativo.y, finRelativo.x, finRelativo.y, LIMITE_PLANETAS);
        }
    }
    return primero;
}

Vector2D factorGravitatorio(Vector2D desplazamiento) {
    const double distanciaCuadrada = productoPunto(desplazamiento, desplazamiento);
    return desplazamiento * (G / (distanciaCuadrada * sqrt(distanciaCuadrada)));
}

void Simulador::calcularAceleraciones(const Vector2D posiciones[], Vector2D aceleraciones[]) const {
    for (int i = 0; i < cantidad_; ++i) {
        aceleraciones[i] = factorGravitatorio(estrella_.posicion() - posiciones[i]) * estrella_.masa();
    }
    for (int i = 0; i < cantidad_; ++i) {
        for (int j = i + 1; j < cantidad_; ++j) {
            const Vector2D factor = factorGravitatorio(posiciones[j] - posiciones[i]);
            aceleraciones[i] = aceleraciones[i] + factor * planetas_[j].masa();
            aceleraciones[j] = aceleraciones[j] - factor * planetas_[i].masa();
        }
    }
}

void Simulador::actualizarAceleraciones() {
    Vector2D posiciones[MAX_PLANETAS];
    Vector2D aceleraciones[MAX_PLANETAS];
    for (int i = 0; i < cantidad_; ++i) {
        posiciones[i] = planetas_[i].posicion();
    }
    calcularAceleraciones(posiciones, aceleraciones);
    for (int i = 0; i < cantidad_; ++i) {
        planetas_[i].actualizarAceleracion(aceleraciones[i]);
    }
}

bool Simulador::avanzar() {
    cantidadSalidas_ = 0;
    if (detenido()) {
        return false;
    }

    Vector2D nuevasPosiciones[MAX_PLANETAS];
    Vector2D nuevasAceleraciones[MAX_PLANETAS];
    for (int i = 0; i < cantidad_; ++i) {
        const CuerpoCeleste& cuerpo = planetas_[i];
        nuevasPosiciones[i] = cuerpo.posicion() + cuerpo.velocidad() * PASO
                              + cuerpo.aceleracion() * (0.5 * PASO * PASO);
    }
    // Se conserva el último estado válido si el nuevo paso cruza un umbral.
    encuentro_ = detectarEncuentro(nuevasPosiciones);
    if (encuentro_.detectado()) {
        return false;
    }

    calcularAceleraciones(nuevasPosiciones, nuevasAceleraciones);
    for (int i = 0; i < cantidad_; ++i) {
        CuerpoCeleste& cuerpo = planetas_[i];
        const Vector2D velocidad = cuerpo.velocidad()
                                  + (cuerpo.aceleracion() + nuevasAceleraciones[i]) * (0.5 * PASO);
        cuerpo.actualizarPosicion(nuevasPosiciones[i]);
        cuerpo.actualizarVelocidad(velocidad);
        cuerpo.actualizarAceleracion(nuevasAceleraciones[i]);
    }
    ++pasos_;
    retirarFueraDelDominio();
    return true;
}

void Simulador::retirarFueraDelDominio() {
    const double limite = sistemaSolar_ ? LIMITE_DOMINIO_SOLAR : LIMITE_DOMINIO;
    int activos = 0;
    for (int i = 0; i < cantidad_; ++i) {
        if (modulo(planetas_[i].posicion()) > limite) {
            planetas_[i].desactivar();
            salidas_[cantidadSalidas_++] = planetas_[i];
        } else {
            planetas_[activos++] = planetas_[i];
        }
    }
    cantidad_ = activos;
    if (cantidadSalidas_ > 0 && cantidad_ > 0) {
        // El siguiente paso comienza con la gravedad del conjunto aún activo.
        actualizarAceleraciones();
    }
}

const char* Simulador::nombreCuerpo(int id) const {
    for (int i = 0; i < cantidad_; ++i) {
        if (planetas_[i].id() == id) return planetas_[i].nombre();
    }
    return NOMBRES[id];
}

// =====================================================
// CONDICIONES INICIALES
// =====================================================

struct CuerpoSolar {
    const char* nombre;
    double masaUMT;
    Vector2D posicionKm;
    Vector2D velocidadKmS;
};

// JPL Horizons, JD 2461377.5 TDB. Centro 500@10, eclíptica J2000.
// Vectores geométricos de los centros de los cuerpos, componentes x e y.
constexpr CuerpoSolar CUERPOS_SOLARES[] = {
    {"Mercurio", 0.0553, {-5.909583746624921E+07, -1.367958000265059E+07}, {8.695069864360355E-01, -4.536433046049387E+01}},
    {"Venus", 0.815, {-8.312700685721756E+06, 1.072868548078537E+08}, {-3.503473782472167E+01, -2.893613398244657E+00}},
    {"Tierra", 1.0, {4.936408027937470E+07, 1.389793984780008E+08}, {-2.855497787260953E+01, 9.869173093695817E+00}},
    {"Marte", 0.107, {-1.041430484132647E+08, 2.196134771496666E+08}, {-2.097628960471287E+01, -8.321669500283301E+00}},
    {"Jupiter", 317.83, {-5.744904049980410E+08, 5.521726948715813E+08}, {-9.214318985246754E+00, -8.819048927788117E+00}},
    {"Saturno", 95.16, {1.371411988419218E+09, 3.156093566374197E+08}, {-2.700965539691330E+00, 9.387038609512064E+00}},
    {"Urano", 14.5, {1.302658780218965E+09, 2.598405430226583E+09}, {-6.148020523754232E+00, 2.729770537377130E+00}},
    {"Neptuno", 17.1, {4.461926023458125E+09, 2.361662946216949E+08}, {-3.329044940897667E-01, 5.454223790216787E+00}},
    {"Pluton", 0.0022, {3.011825873049860E+09, -4.383645002202384E+09}, {4.608691624127061E+00, 1.839654964132627E+00}},
};
constexpr int CANTIDAD_SOLAR = sizeof(CUERPOS_SOLARES) / sizeof(CUERPOS_SOLARES[0]);
static_assert(CANTIDAD_SOLAR <= MAX_PLANETAS);

void sortearAngulos(mt19937& generador, int cantidad, double angulos[], double amplitud) {
    int orden[MAX_PLANETAS];
    iota(orden, orden + cantidad, 0);
    shuffle(orden, orden + cantidad, generador);
    const double sector = 2.0 * PI / cantidad;
    const double fase = uniform_real_distribution<double>(0.0, 2.0 * PI)(generador);
    uniform_real_distribution<double> variacion(-amplitud, amplitud);
    for (int i = 0; i < cantidad; ++i) {
        angulos[orden[i]] = fase + (i + variacion(generador)) * sector;
    }
}

bool posicionesIniciales(const ConfiguracionSistema& configuracion, mt19937& generador,
                         double angulos[], Vector2D posiciones[]) {
    const int cantidad = configuracion.cantidad;
    if (cantidad == 0) return true;
    int parCercano[2] = {};
    double menorSuma = numeric_limits<double>::infinity();
    for (int i = 0; i < cantidad; ++i) {
        const double radio = configuracion.planetas[i].distancia;
        if (radio < LIMITE_ESTRELLA) return false;
        for (int j = 0; j < i; ++j) {
            const double suma = radio + configuracion.planetas[j].distancia;
            if (suma < LIMITE_PLANETAS) return false;
            if (suma < menorSuma) {
                menorSuma = suma;
                parCercano[0] = i;
                parCercano[1] = j;
            }
        }
    }

    const int maxIntentos = 1024;
    uniform_real_distribution<double> anguloLibre(0.0, 2.0 * PI);
    // Alterna sectores con variación, sectores equidistantes y ángulos libres.
    for (int intento = 0; intento < maxIntentos; ++intento) {
        if (intento % 3 == 2) {
            for (int i = 0; i < cantidad; ++i) angulos[i] = anguloLibre(generador);
            // En parte de los intentos, maximiza la separación del par de menor radio combinado.
            if (intento % 2 == 0) angulos[parCercano[1]] = angulos[parCercano[0]] + PI;
        } else {
            sortearAngulos(generador, cantidad, angulos, intento % 3 == 0 ? 0.25 : 0.0);
        }

        bool compatibles = true;
        for (int i = 0; i < cantidad && compatibles; ++i) {
            const double radio = configuracion.planetas[i].distancia;
            const double angulo = angulos[i];
            posiciones[i] = {radio * cos(angulo), radio * sin(angulo)};
            // Evita que el redondeo coloque el radio mínimo dentro del umbral solar.
            if (productoPunto(posiciones[i], posiciones[i]) < LIMITE_ESTRELLA * LIMITE_ESTRELLA) {
                posiciones[i] = posiciones[i] * (1.0 + 4.0 * numeric_limits<double>::epsilon());
            }
            for (int j = 0; j < i && compatibles; ++j) {
                const Vector2D separacion = posiciones[i] - posiciones[j];
                compatibles = productoPunto(separacion, separacion) >= LIMITE_PLANETAS * LIMITE_PLANETAS;
            }
        }
        if (compatibles) return true;
    }
    return false;
}

void Simulador::reiniciar(const ConfiguracionSistema& configuracion) {
    if (configuracion.cantidad < 0 || configuracion.cantidad > MAX_PLANETAS) {
        throw invalid_argument("La cantidad de planetas debe estar entre 0 y " + to_string(MAX_PLANETAS) + ".");
    }
    mt19937 generador(configuracion.semilla);
    double angulos[MAX_PLANETAS];
    Vector2D posiciones[MAX_PLANETAS];
    if (!configuracion.sistemaSolar && !posicionesIniciales(configuracion, generador, angulos, posiciones)) {
        throw invalid_argument("Las posiciones iniciales cruzan un umbral de encuentro cercano.");
    }

    semilla_ = configuracion.semilla;
    sistemaSolar_ = configuracion.sistemaSolar;
    cantidad_ = configuracion.cantidad;
    cantidadSalidas_ = 0;
    pasos_ = 0;
    encuentro_ = {};
    estrella_ = CuerpoCeleste(0, Categoria::Estrella, configuracion.masaEstrella, {}, {});

    if (sistemaSolar_) {
        cantidad_ = CANTIDAD_SOLAR;
        for (int i = 0; i < cantidad_; ++i) {
            const CuerpoSolar& cuerpo = CUERPOS_SOLARES[i];
            planetas_[i] = CuerpoCeleste(i + 1, Categoria::Planeta, cuerpo.masaUMT * MASA_TIERRA,
                                       cuerpo.posicionKm * 1000.0, cuerpo.velocidadKmS * 1000.0, cuerpo.nombre);
        }
        actualizarAceleraciones();
        return;
    }

    uniform_real_distribution<double> desviacion(0.08, 0.12);
    bernoulli_distribution aumentar;
    for (int i = 0; i < cantidad_; ++i) {
        const PlanetaInicial& planeta = configuracion.planetas[i];
        const double radio = planeta.distancia;
        const double angulo = angulos[i];
        const double diferencia = desviacion(generador);
        const double factorOrbital = aumentar(generador) ? 1.0 + diferencia : 1.0 - diferencia;
        const double rapidez = factorOrbital * sqrt(G * estrella_.masa() / radio);
        const Vector2D tangente = {-sin(angulo), cos(angulo)};
        planetas_[i] = CuerpoCeleste(i + 1, Categoria::Planeta, planeta.masa, posiciones[i], tangente * rapidez);
    }
    actualizarAceleraciones();
}

// =====================================================
// EXPORTACION DE RESULTADOS TXT
// =====================================================

void abrirArchivo(ofstream& archivo, const fs::path& ruta) {
    archivo.exceptions(ios::failbit | ios::badbit);
    archivo.imbue(locale::classic());
    try {
        archivo.open(ruta);
    } catch (const ios_base::failure&) {
        throw runtime_error("No se pudo abrir " + ruta.string());
    }
    archivo << scientific << setprecision(numeric_limits<double>::max_digits10 - 1);
}

void Exportacion::iniciar(const Simulador& simulador) {
    const fs::path raiz = "resultados";
    fs::create_directories(raiz);
    const string prefijo = simulador.sistemaSolar() ? "sistema_solar_2026-12-03"
                           : "semilla_" + to_string(simulador.semilla())
                             + "_p" + to_string(simulador.cantidad()) + "_completo";
    for (int numero = 1; ; ++numero) {
        carpeta_ = raiz / (prefijo + "_" + to_string(numero));
        if (fs::create_directory(carpeta_)) {
            break;
        }
    }

    abrirArchivo(datos_, carpeta_ / "planetas.txt");
    datos_ << "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,ax_m_s2,ay_m_s2,estado\n";
    ultimoPaso_ = -1;
    abrirArchivo(bitacora_, carpeta_ / "ejecucion.txt");
    bitacora_ << "semilla=" << simulador.semilla() << "\nplanetas=" << simulador.cantidad()
              << "\nmodelo=completo\nperfil=" << (simulador.sistemaSolar() ? "sistema_solar" : "manual")
              << "\npaso_s=" << PASO
              << "\nmasa_sol_kg=" << simulador.estrella().masa()
              << "\npasos_por_registro=" << PASOS_ENTRE_REGISTROS << '\n';
    if (simulador.sistemaSolar()) {
        bitacora_ << "epoca_horizons=" << EPOCA_SOLAR << "\ndominio_ua=" << LIMITE_DOMINIO_SOLAR / UA << '\n';
    }
    for (int i = 0; i < simulador.cantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.planeta(i);
        bitacora_ << "cuerpo=" << planeta.id() << " categoria=planeta nombre=" << planeta.nombre() << '\n';
    }
    guardarEstado(simulador);
    bitacora_.flush();
    if (simulador.sistemaSolar()) {
        cout << "Sistema Solar (" << EPOCA_SOLAR << ')';
    } else {
        cout << "Semilla " << simulador.semilla();
    }
    cout << ", resultados en " << carpeta_.string() << endl;
}

void Exportacion::guardarCuerpo(const CuerpoCeleste& cuerpo, long long paso) {
    const Vector2D posicion = cuerpo.posicion();
    const Vector2D velocidad = cuerpo.velocidad();
    const Vector2D aceleracion = cuerpo.aceleracion();
    datos_ << static_cast<double>(paso) * PASO << ',' << cuerpo.id() << ',' << cuerpo.masa() << ','
           << posicion.x << ',' << posicion.y << ',' << velocidad.x << ',' << velocidad.y << ','
           << aceleracion.x << ',' << aceleracion.y << ','
           << (cuerpo.activo() ? "activo" : "salida_del_dominio") << '\n';
}

void Exportacion::guardarEstado(const Simulador& simulador) {
    const long long paso = simulador.pasos();
    if (ultimoPaso_ == paso) {
        return;
    }
    // Los que salen en este paso se ubican junto a los activos en su orden original.
    const CuerpoCeleste* porId[MAX_PLANETAS + 1] = {};
    for (int i = 0; i < simulador.cantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.planeta(i);
        porId[planeta.id()] = &planeta;
    }
    for (int i = 0; i < simulador.cantidadSalidas(); ++i) {
        const CuerpoCeleste& planeta = simulador.salida(i);
        porId[planeta.id()] = &planeta;
    }
    for (int id = 1; id <= MAX_PLANETAS; ++id) {
        if (porId[id] != nullptr) {
            guardarCuerpo(*porId[id], paso);
        }
    }
    datos_.flush();
    ultimoPaso_ = paso;
}

void Exportacion::registrarSalida(const CuerpoCeleste& cuerpo, long long paso) {
    bitacora_ << "evento=salida_del_dominio tiempo_s=" << static_cast<double>(paso) * PASO
              << " id=" << cuerpo.id() << " distancia_m=" << modulo(cuerpo.posicion()) << endl;
}

void Exportacion::registrarEncuentro(const Simulador& simulador) {
    const Encuentro& encuentro = simulador.encuentro();
    bitacora_ << "evento=encuentro_cercano ultimo_tiempo_valido_s=" << simulador.tiempo()
              << " tiempo_cruce_estimado_s=" << simulador.tiempo() + encuentro.fraccionCruce * PASO
              << " tiempo_minimo_estimado_s=" << simulador.tiempo() + encuentro.fraccionMinima * PASO
              << " id_1=" << encuentro.id1 << " id_2=" << encuentro.id2
              << " distancia_minima_estimada_m=" << encuentro.distancia << endl;
    cout << "Encuentro cercano: " << simulador.nombreCuerpo(encuentro.id1) << " y "
         << simulador.nombreCuerpo(encuentro.id2) << ". Tiempo del ultimo estado valido: "
         << simulador.tiempo() << " s." << endl;
}

void Exportacion::finalizar(const Simulador& simulador, const char* motivo) {
    guardarEstado(simulador);
    bitacora_ << "fin=" << motivo << " tiempo_s=" << simulador.tiempo() << '\n';
    datos_.close();
    bitacora_.close();
}

// =====================================================
// COORDINACION DE LA FISICA Y LA EXPORTACION
// =====================================================

void Ejecucion::iniciar(const ConfiguracionSistema& configuracion) {
    simulador_.reiniciar(configuracion);
    exportacion_.iniciar(simulador_);
}

bool Ejecucion::avanzar() {
    if (simulador_.detenido()) {
        return false;
    }
    if (!simulador_.avanzar()) {
        exportacion_.registrarEncuentro(simulador_);
        exportacion_.guardarEstado(simulador_);
        return false;
    }
    for (int i = 0; i < simulador_.cantidadSalidas(); ++i) {
        exportacion_.registrarSalida(simulador_.salida(i), simulador_.pasos());
    }
    if (simulador_.pasos() % PASOS_ENTRE_REGISTROS == 0 || simulador_.cantidadSalidas() > 0
        || simulador_.detenido()) {
        exportacion_.guardarEstado(simulador_);
    }
    return true;
}

void Ejecucion::finalizar(const char* motivo) { exportacion_.finalizar(simulador_, motivo); }

// =====================================================
// ENTRADA DE PARAMETROS
// =====================================================

bool leerEstrellaYCantidad(ConfiguracionSistema& configuracion) {
    string linea;
    configuracion.sistemaSolar = false;
    cout << "Escribe S para cargar el Sistema Solar con Pluton, o ingresa una masa para configurar otro sistema.\n";
    while (true) {
        cout << "Masa del Sol (UMS): ";
        if (!getline(cin, linea)) return false;
        if (linea == "S" || linea == "s") {
            configuracion.sistemaSolar = true;
            configuracion.masaEstrella = MASA_SOL;
            configuracion.cantidad = CANTIDAD_SOLAR;
            return true;
        }
        istringstream entrada(linea);
        double masa;
        if ((entrada >> masa) && (entrada >> ws).eof() && masa > 0.0 && masa <= 3.0) {
            configuracion.masaEstrella = masa * MASA_SOL;
            break;
        }
        cout << "Ingrese una masa mayor que 0 y menor o igual que 3 UMS.\n";
    }

    while (true) {
        cout << "Cantidad de planetas: ";
        if (!getline(cin, linea)) return false;
        istringstream entrada(linea);
        int cantidad;
        if ((entrada >> cantidad) && (entrada >> ws).eof() && cantidad >= 0 && cantidad <= MAX_PLANETAS) {
            configuracion.cantidad = cantidad;
            break;
        }
        cout << "Ingrese un entero entre 0 y " << MAX_PLANETAS << ".\n";
    }
    return true;
}

bool leerPlanetas(ConfiguracionSistema& configuracion) {
    string linea;
    for (int i = 0; i < configuracion.cantidad; ++i) {
        while (true) {
            cout << "Planeta " << i + 1 << " (UMT UA): ";
            if (!getline(cin, linea)) return false;
            istringstream entrada(linea);
            double masa, distancia;
            if (!(entrada >> masa >> distancia) || !(entrada >> ws).eof()) {
                cout << "Ingrese dos numeros en la misma linea, separados por un espacio.\n";
            } else if (!isfinite(masa) || masa < 0.0 || masa > LIMITE_MASA_PLANETA_UMT) {
                cout << "Ingrese una masa entre 0 y " << LIMITE_MASA_PLANETA_UMT << " UMT.\n";
            } else if (!(distancia >= 0.0 && distancia <= LIMITE_DOMINIO_UA)) {
                cout << "Ingrese una distancia entre 0 y " << LIMITE_DOMINIO_UA << " UA.\n";
            } else if (distancia < LIMITE_ESTRELLA_UA) {
                cout << "La distancia inicial queda dentro del umbral de encuentro con el Sol ("
                     << LIMITE_ESTRELLA_UA << " UA). Ingrese otra distancia.\n";
            } else {
                configuracion.planetas[i] = {masa * MASA_TIERRA, distancia * UA};
                break;
            }
        }
    }
    return true;
}

bool leerConfiguracion(ConfiguracionSistema& configuracion) {
    if (!leerEstrellaYCantidad(configuracion)) return false;
    if (configuracion.sistemaSolar) return true;
    while (leerPlanetas(configuracion)) {
        mt19937 generador(configuracion.semilla);
        double angulos[MAX_PLANETAS];
        Vector2D posiciones[MAX_PLANETAS];
        if (posicionesIniciales(configuracion, generador, angulos, posiciones)) return true;
        cout << "No se encontraron posiciones con una separacion inicial de 0.03 UA entre planetas.\n"
                "Vuelve a ingresar los datos de los planetas con otras distancias.\n";
    }
    return false;
}

#ifdef SIMULADOR_CON_SFML
// =====================================================
// MENU DE TERMINAL DURANTE LA SIMULACION
// =====================================================

Visualizacion::Entrada interpretarTecla(int tecla) {
    using Visualizacion::Accion;
    switch (tecla) {
        case 27: return {Accion::Cerrar};
        case ' ': return {Accion::Pausa};
        case 'r': case 'R': return {Accion::Reiniciar};
        case 'n': case 'N': return {Accion::NuevoSistema};
        case '1': return {Accion::CambiarVelocidad, 0.1};
        case '2': return {Accion::CambiarVelocidad, 1.0};
        case '3': return {Accion::CambiarVelocidad, 2.0};
        case '4': return {Accion::CambiarVelocidad, 5.0};
        case '5': return {Accion::CambiarVelocidad, 10.0};
        case '9': return {Accion::CambiarVelocidad, 1000.0};
        default: return {};
    }
}

class MenuTerminal {
public:
    MenuTerminal();
    Visualizacion::Entrada leer();

private:
#ifdef _WIN32
    HANDLE entrada_ = GetStdHandle(STD_INPUT_HANDLE);
    bool pulsadas_[256] = {};
#endif
    bool disponible_ = false;
};

MenuTerminal::MenuTerminal() {
#ifdef _WIN32
    DWORD modo = 0;
    disponible_ = GetConsoleMode(entrada_, &modo) != 0;
#else
    disponible_ = isatty(STDIN_FILENO) != 0;
#endif
    if (!disponible_) {
        cout << "Para usar el menu, ejecuta el programa en una terminal interactiva.\n" << flush;
        return;
    }
    cout << "\nControles desde la terminal\n"
            "  Espacio       Pausar o reanudar\n"
            "  R             Reiniciar el mismo sistema\n"
            "  N             Configurar otro sistema\n"
            "  1 / 2 / 3 / 4 / 5    Velocidad 0.1x / 1x / 2x / 5x / 10x\n"
            "  9             Velocidad 1000x\n"
            "  Esc           Guardar y salir\n"
            "Ventana: Q / E para zoom, arrastre para mover la vista.\n";
#ifdef _WIN32
    cout << "Vuelve a la terminal y pulsa una tecla del menu sin Enter.\n\n" << flush;
#else
    cout << "Vuelve a la terminal y escribe la opcion seguida de Enter. Escribe esc para salir.\n\n" << flush;
#endif
}

Visualizacion::Entrada MenuTerminal::leer() {
    if (!disponible_) return {};
#ifdef _WIN32
    DWORD pendientes = 0;
    if (!GetNumberOfConsoleInputEvents(entrada_, &pendientes)) {
        disponible_ = false;
        return {};
    }
    for (DWORD i = 0; i < min(pendientes, 64UL); ++i) {
        INPUT_RECORD registro{};
        DWORD leidos = 0;
        if (!ReadConsoleInputW(entrada_, &registro, 1, &leidos) || leidos == 0) return {};
        if (registro.EventType != KEY_EVENT) continue;
        const KEY_EVENT_RECORD& tecla = registro.Event.KeyEvent;
        const auto codigo = tecla.wVirtualKeyCode;
        if (codigo >= 256) continue;
        const bool repetida = pulsadas_[codigo];
        pulsadas_[codigo] = tecla.bKeyDown != 0;
        if (tecla.bKeyDown && !repetida) {
            const auto entrada = interpretarTecla(tecla.uChar.UnicodeChar);
            if (entrada.accion != Visualizacion::Accion::Ninguna) return entrada;
        }
    }
#else
    pollfd entrada{STDIN_FILENO, POLLIN, 0};
    if (poll(&entrada, 1, 0) > 0) {
        string linea;
        if (!getline(cin, linea)) {
            disponible_ = false;
        } else if (linea == "esc" || linea == "ESC") {
            return interpretarTecla(27);
        } else if (linea.size() == 1) {
            return interpretarTecla(linea[0]);
        }
    }
#endif
    return {};
}
#endif

// =====================================================
// OPCIONES Y COORDINACION GENERAL
// =====================================================

struct Opciones {
    optional<unsigned> semilla;
    bool sinGraficos = false;
    unsigned pasos = 8760;
    bool ayuda = false;
};

unsigned leerEntero(string_view valor, string_view opcion) {
    unsigned numero = 0;
    const auto resultado = from_chars(valor.data(), valor.data() + valor.size(), numero);
    if (resultado.ec != errc{} || resultado.ptr != valor.data() + valor.size()) {
        throw invalid_argument("Entero no valido para " + string(opcion) + ": " + string(valor));
    }
    return numero;
}

Opciones leerOpciones(int argc, char* argv[]) {
    Opciones opciones;
    bool pasosIndicados = false;
    for (int i = 1; i < argc; ++i) {
        const string_view opcion = argv[i];
        if (opcion == "--ayuda") {
            opciones.ayuda = true;
        } else if (opcion == "--sin-graficos") {
            opciones.sinGraficos = true;
        } else if (opcion == "--semilla" || opcion == "--pasos") {
            if (++i == argc) {
                throw invalid_argument("Falta el valor de " + string(opcion));
            }
            const unsigned valor = leerEntero(argv[i], opcion);
            if (opcion == "--semilla") {
                opciones.semilla = valor;
            } else {
                opciones.pasos = valor;
                pasosIndicados = true;
            }
        } else {
            throw invalid_argument("Opcion desconocida: " + string(opcion));
        }
    }
    if (pasosIndicados && !opciones.sinGraficos) {
        throw invalid_argument("--pasos requiere --sin-graficos.");
    }
    return opciones;
}

void ejecutarSinGraficos(const ConfiguracionSistema& configuracion, unsigned pasos) {
    Ejecucion ejecucion;
    ejecucion.iniciar(configuracion);
    for (unsigned i = 0; i < pasos && !ejecucion.simulador().detenido(); ++i) {
        ejecucion.avanzar();
    }
    const Simulador& simulador = ejecucion.simulador();
    const char* motivo = "limite_de_pasos";
    if (simulador.encuentro().detectado()) {
        motivo = "encuentro_cercano";
    } else if (simulador.cantidad() == 0) {
        motivo = "sin_planetas_activos";
    }
    ejecucion.finalizar(motivo);
    cout << "Fin: " << motivo << ". Pasos completados: " << simulador.pasos() << endl;
}

int main(int argc, char* argv[]) {
    try {
        Opciones opciones = leerOpciones(argc, argv);
        if (opciones.ayuda) {
            cout << "Uso: SimuladorGravitatorio [--semilla N] [--sin-graficos [--pasos N]]\n"
                    "Ingrese las masas, la cantidad de planetas y sus distancias en la terminal.\n";
            return EXIT_SUCCESS;
        }
#ifndef SIMULADOR_CON_SFML
        if (!opciones.sinGraficos) {
            throw invalid_argument("Esta compilacion requiere --sin-graficos.");
        }
#endif
        ConfiguracionSistema configuracion;
        while (true) {
            configuracion.semilla = opciones.semilla ? *opciones.semilla : random_device{}();
            if (!leerConfiguracion(configuracion)) break;
            if (opciones.sinGraficos) {
                ejecutarSinGraficos(configuracion, opciones.pasos);
                break;
            }
#ifdef SIMULADOR_CON_SFML
            MenuTerminal menu;
            if (!Visualizacion::ejecutar(configuracion, [&menu] { return menu.leer(); })) break;
            if (opciones.semilla) ++*opciones.semilla;
#endif
        }
    } catch (const exception& error) {
        cerr << "Error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
