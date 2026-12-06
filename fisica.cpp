#include "simulador.hpp"

#include <cmath>
#include <cstdlib>
#include <stdexcept>

using namespace std;

const double PI = 3.141592653589793;
const char* const NOMBRES[] = {
    "Sol", "Planeta 1", "Planeta 2", "Planeta 3", "Planeta 4", "Planeta 5",
    "Planeta 6", "Planeta 7", "Planeta 8", "Planeta 9"
};

double modulo(Vector2D v) { return sqrt(v.x * v.x + v.y * v.y); }

// Calcula la menor separacion entre dos cuerpos durante un paso linealizado.
double distanciaMinima(Vector2D inicio, Vector2D fin) {
    const double dx = fin.x - inicio.x;
    const double dy = fin.y - inicio.y;
    const double longitud2 = dx * dx + dy * dy;
    double fraccion = 0.0;
    if (longitud2 > 0.0) fraccion = -(inicio.x * dx + inicio.y * dy) / longitud2;
    if (fraccion < 0.0) fraccion = 0.0;
    if (fraccion > 1.0) fraccion = 1.0;
    return hypot(inicio.x + fraccion * dx, inicio.y + fraccion * dy);
}

CuerpoCeleste::CuerpoCeleste() = default;

CuerpoCeleste::CuerpoCeleste(int id, Categoria categoria, double masa,
                             Vector2D posicion, Vector2D velocidad, const char* nombre)
    : id_(id), nombre_(nombre ? nombre : NOMBRES[id]), categoria_(categoria),
      masa_(masa), posicion_(posicion), velocidad_(velocidad), activo_(true) {}

int CuerpoCeleste::id() const { return id_; }
const char* CuerpoCeleste::nombre() const { return nombre_; }
Categoria CuerpoCeleste::categoria() const { return categoria_; }
double CuerpoCeleste::masa() const { return masa_; }
Vector2D CuerpoCeleste::posicion() const { return posicion_; }
Vector2D CuerpoCeleste::velocidad() const { return velocidad_; }
Vector2D CuerpoCeleste::aceleracion() const { return aceleracion_; }
bool CuerpoCeleste::activo() const { return activo_; }
void CuerpoCeleste::actualizarPosicion(Vector2D posicion) { posicion_ = posicion; }
void CuerpoCeleste::actualizarVelocidad(Vector2D velocidad) { velocidad_ = velocidad; }
void CuerpoCeleste::actualizarAceleracion(Vector2D aceleracion) { aceleracion_ = aceleracion; }
void CuerpoCeleste::desactivar() { activo_ = false; }

Simulador::Simulador() : planetas_(new CuerpoCeleste[MAX_PLANETAS]) {}
Simulador::~Simulador() { delete[] planetas_; }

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

    // La rapidez inicial es kepleriana; la evolucion posterior incluye perturbaciones mutuas.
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

    // Primero se obtienen todas las posiciones nuevas.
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

    // Las aceleraciones nuevas usan simultaneamente esas posiciones.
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

Encuentro Simulador::detectarEncuentro(const Vector2D posiciones[]) const {
    for (int i = 0; i < cantidad_; ++i) {
        const Vector2D p = planetas_[i].posicion();
        const Vector2D fin = posiciones[i];
        const double distanciaSol = distanciaMinima(p, fin);
        if (distanciaSol < LIMITE_ESTRELLA) {
            return {planetas_[i].id(), estrella_.id(), distanciaSol};
        }
        for (int j = i + 1; j < cantidad_; ++j) {
            const Vector2D otro = planetas_[j].posicion();
            const Vector2D inicioRelativo = {p.x - otro.x, p.y - otro.y};
            const Vector2D finRelativo = {fin.x - posiciones[j].x, fin.y - posiciones[j].y};
            const double distancia = distanciaMinima(inicioRelativo, finRelativo);
            if (distancia < LIMITE_PLANETAS) {
                return {planetas_[i].id(), planetas_[j].id(), distancia};
            }
        }
    }
    return {};
}

void Simulador::retirarFueraDelDominio() {
    const double limite = sistemaSolar_ ? LIMITE_DOMINIO_SOLAR : LIMITE_DOMINIO;
    int activos = 0;
    // Conservamos una copia de cada planeta que cruza el dominio para exportarla.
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
