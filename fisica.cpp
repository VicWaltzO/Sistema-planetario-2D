#include "simulador.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>


using namespace std;
namespace fs = filesystem;

const double G = 6.67430e-11;
const double LIMITE_MASA_PLANETA_UMT = 150.0;
const double PI = 3.141592653589793;
const double LIMITE_ESTRELLA_UA = 0.06;
const double LIMITE_ESTRELLA = LIMITE_ESTRELLA_UA * UA;
const double LIMITE_PLANETAS = 0.03 * UA;
const double LIMITE_DOMINIO_UA = 15.0;
const double LIMITE_DOMINIO = LIMITE_DOMINIO_UA * UA;
const double LIMITE_DOMINIO_SOLAR = 60.0 * UA;
const char EPOCA_SOLAR[] = "2026-12-03 00:00 TDB";
const int PASOS_ENTRE_REGISTROS = 120;
const char* const NOMBRES[] = {
    "Sol", "Planeta 1", "Planeta 2", "Planeta 3", "Planeta 4", "Planeta 5",
    "Planeta 6", "Planeta 7", "Planeta 8", "Planeta 9"
};

// =====================================================
// OPERACIONES VECTORIALES
// =====================================================

double modulo(Vector2D v) { return sqrt(v.x * v.x + v.y * v.y); }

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
    fraccionMinima = a > 0.0 ? -b / a : 0.0;
    if (fraccionMinima < 0.0) fraccionMinima = 0.0;
    if (fraccionMinima > 1.0) fraccionMinima = 1.0;
    minima = hypot(x + dx * fraccionMinima, y + dy * fraccionMinima);
    if (c < 0.0) {
        cruce = 0.0;
        return true;
    }
    if (minima >= limite || a == 0.0) return false;
    double discriminante = b * b - a * c;
    if (discriminante < 0.0) discriminante = 0.0;
    cruce = c / (-b + sqrt(discriminante));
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
            const Vector2D otro = planetas_[j].posicion();
            const Vector2D inicioRelativo = {p.x - otro.x, p.y - otro.y};
            const Vector2D finRelativo = {fin.x - posiciones[j].x, fin.y - posiciones[j].y};
            considerarEncuentro(primero, planetas_[i].id(), planetas_[j].id(),
                                inicioRelativo.x, inicioRelativo.y, finRelativo.x, finRelativo.y, LIMITE_PLANETAS);
        }
    }
    return primero;
}

void Simulador::calcularAceleraciones(const Vector2D posiciones[], Vector2D aceleraciones[]) const {
    for (int i = 0; i < cantidad_; ++i) {
        const double x = posiciones[i].x;
        const double y = posiciones[i].y;
        const double distancia2 = x * x + y * y;
        const double factor = -G * estrella_.masa() / (distancia2 * sqrt(distancia2));
        aceleraciones[i] = {factor * x, factor * y};
    }
    for (int i = 0; i < cantidad_; ++i) {
        for (int j = i + 1; j < cantidad_; ++j) {
            const double dx = posiciones[j].x - posiciones[i].x;
            const double dy = posiciones[j].y - posiciones[i].y;
            const double distancia2 = dx * dx + dy * dy;
            const double factor = G / (distancia2 * sqrt(distancia2));
            aceleraciones[i].x += factor * planetas_[j].masa() * dx;
            aceleraciones[i].y += factor * planetas_[j].masa() * dy;
            aceleraciones[j].x -= factor * planetas_[i].masa() * dx;
            aceleraciones[j].y -= factor * planetas_[i].masa() * dy;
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
        nuevasPosiciones[i].x = cuerpo.posicion().x + cuerpo.velocidad().x * PASO
                               + 0.5 * cuerpo.aceleracion().x * PASO * PASO;
        nuevasPosiciones[i].y = cuerpo.posicion().y + cuerpo.velocidad().y * PASO
                               + 0.5 * cuerpo.aceleracion().y * PASO * PASO;
    }
    // Se conserva el último estado válido si el nuevo paso cruza un umbral.
    encuentro_ = detectarEncuentro(nuevasPosiciones);
    if (encuentro_.detectado()) {
        return false;
    }

    calcularAceleraciones(nuevasPosiciones, nuevasAceleraciones);
    for (int i = 0; i < cantidad_; ++i) {
        CuerpoCeleste& cuerpo = planetas_[i];
        const Vector2D velocidad = {
            cuerpo.velocidad().x + 0.5 * (cuerpo.aceleracion().x + nuevasAceleraciones[i].x) * PASO,
            cuerpo.velocidad().y + 0.5 * (cuerpo.aceleracion().y + nuevasAceleraciones[i].y) * PASO
        };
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

// rand() se reinicia con la semilla en cada reinicio para repetir el sistema.
double aleatorio01() { return static_cast<double>(rand()) / RAND_MAX; }

bool posicionesIniciales(const ConfiguracionSistema& configuracion,
                         double angulos[], Vector2D posiciones[]) {
    for (int intento = 0; intento < 1000; ++intento) {
        bool separados = true;
        for (int i = 0; i < configuracion.cantidad; ++i) {
            const double radio = configuracion.planetas[i].distancia;
            angulos[i] = 2.0 * PI * aleatorio01();
            posiciones[i] = {radio * cos(angulos[i]), radio * sin(angulos[i])};
            for (int j = 0; j < i; ++j) {
                const double dx = posiciones[i].x - posiciones[j].x;
                const double dy = posiciones[i].y - posiciones[j].y;
                if (dx * dx + dy * dy < LIMITE_PLANETAS * LIMITE_PLANETAS) {
                    separados = false;
                }
            }
        }
        if (separados) return true;
    }
    return false;
}

void Simulador::reiniciar(const ConfiguracionSistema& configuracion) {
    if (configuracion.cantidad < 0 || configuracion.cantidad > MAX_PLANETAS ||
        (!configuracion.sistemaSolar && (configuracion.cantidad < 2 || configuracion.cantidad > MAX_PLANETAS_MANUALES))) {
        throw invalid_argument("Cantidad de planetas fuera del rango permitido.");
    }
    srand(configuracion.semilla);
    double angulos[MAX_PLANETAS];
    Vector2D posiciones[MAX_PLANETAS];
    if (!configuracion.sistemaSolar && !posicionesIniciales(configuracion, angulos, posiciones)) {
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
                                       {cuerpo.posicionKm.x * 1000.0, cuerpo.posicionKm.y * 1000.0},
                                       {cuerpo.velocidadKmS.x * 1000.0, cuerpo.velocidadKmS.y * 1000.0},
                                       cuerpo.nombre);
        }
        actualizarAceleraciones();
        return;
    }

    for (int i = 0; i < cantidad_; ++i) {
        const PlanetaInicial& planeta = configuracion.planetas[i];
        const double radio = planeta.distancia;
        const double angulo = angulos[i];
        const double excentricidad = 0.02 + 0.06 * aleatorio01();
        const double signo = rand() % 2 == 0 ? -1.0 : 1.0;
        const double rapidez = sqrt(G * estrella_.masa() * (1.0 + signo * excentricidad) / radio);
        const Vector2D velocidad = {-sin(angulo) * rapidez, cos(angulo) * rapidez};
        planetas_[i] = CuerpoCeleste(i + 1, Categoria::Planeta, planeta.masa, posiciones[i], velocidad);
    }
    actualizarAceleraciones();
}

// =====================================================
// EXPORTACION DE RESULTADOS TXT
// =====================================================

void abrirArchivo(fstream& archivo, const fs::path& ruta) {
    archivo.exceptions(ios::failbit | ios::badbit);
    try {
        archivo.open(ruta, ios::out | ios::trunc);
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
    datos_ << "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,rapidez_m_s,ax_m_s2,ay_m_s2,estado\n";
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
           << modulo(velocidad) << ','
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

void Ejecucion::finalizar(const char* motivo) {
    if (simulador_.encuentro().detectado()) motivo = "encuentro_cercano";
    else if (simulador_.cantidad() == 0) motivo = "salida_del_dominio";
    exportacion_.finalizar(simulador_, motivo);
}
