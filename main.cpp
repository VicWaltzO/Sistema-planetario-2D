#include "simulador.hpp"

#ifdef SIMULADOR_CON_SFML
#include "visualizacion.hpp"
#endif

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;
namespace fs = filesystem;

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

CuerpoCeleste::CuerpoCeleste(int identificador, double masaKg, Vector2D pos,
                             Vector2D vel, const char* nombreVisible)
    : id(identificador), nombre(nombreVisible ? nombreVisible : NOMBRES[identificador]),
      masa(masaKg), posicion(pos), velocidad(vel), activo(true) {}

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
    estrella_ = CuerpoCeleste(0, configuracion.masaEstrella, {}, {});

    if (sistemaSolar_) {
        cantidad_ = CANTIDAD_SOLAR;
        for (int i = 0; i < cantidad_; ++i) {
            const CuerpoSolar& cuerpo = CUERPOS_SOLARES[i];
            planetas_[i] = CuerpoCeleste(i + 1, cuerpo.masaUMT * MASA_TIERRA,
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
        const double rapidez = sqrt(G * estrella_.masa * (1.0 + signo * excentricidad) / radio);
        const Vector2D velocidad = {-sin(angulo) * rapidez, cos(angulo) * rapidez};
        planetas_[i] = CuerpoCeleste(i + 1, planeta.masa, posiciones[i], velocidad);
    }
    actualizarAceleraciones();
}

void Simulador::calcularAceleraciones(const Vector2D posiciones[], Vector2D aceleraciones[]) const {
    for (int i = 0; i < cantidad_; ++i) {
        const double x = posiciones[i].x;
        const double y = posiciones[i].y;
        const double distancia2 = x * x + y * y;
        const double factor = -G * estrella_.masa / (distancia2 * sqrt(distancia2));
        aceleraciones[i] = {factor * x, factor * y};
    }
    for (int i = 0; i < cantidad_; ++i) {
        for (int j = i + 1; j < cantidad_; ++j) {
            const double dx = posiciones[j].x - posiciones[i].x;
            const double dy = posiciones[j].y - posiciones[i].y;
            const double distancia2 = dx * dx + dy * dy;
            const double factor = G / (distancia2 * sqrt(distancia2));
            aceleraciones[i].x += factor * planetas_[j].masa * dx;
            aceleraciones[i].y += factor * planetas_[j].masa * dy;
            aceleraciones[j].x -= factor * planetas_[i].masa * dx;
            aceleraciones[j].y -= factor * planetas_[i].masa * dy;
        }
    }
}

void Simulador::actualizarAceleraciones() {
    Vector2D posiciones[MAX_PLANETAS];
    Vector2D aceleraciones[MAX_PLANETAS];
    for (int i = 0; i < cantidad_; ++i) {
        posiciones[i] = planetas_[i].posicion;
    }
    calcularAceleraciones(posiciones, aceleraciones);
    for (int i = 0; i < cantidad_; ++i) {
        planetas_[i].aceleracion = aceleraciones[i];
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
        nuevasPosiciones[i].x = cuerpo.posicion.x + cuerpo.velocidad.x * PASO
                               + 0.5 * cuerpo.aceleracion.x * PASO * PASO;
        nuevasPosiciones[i].y = cuerpo.posicion.y + cuerpo.velocidad.y * PASO
                               + 0.5 * cuerpo.aceleracion.y * PASO * PASO;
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
            cuerpo.velocidad.x + 0.5 * (cuerpo.aceleracion.x + nuevasAceleraciones[i].x) * PASO,
            cuerpo.velocidad.y + 0.5 * (cuerpo.aceleracion.y + nuevasAceleraciones[i].y) * PASO
        };
        cuerpo.posicion = nuevasPosiciones[i];
        cuerpo.velocidad = velocidad;
        cuerpo.aceleracion = nuevasAceleraciones[i];
    }
    ++pasos_;
    retirarFueraDelDominio();
    return true;
}

Encuentro Simulador::detectarEncuentro(const Vector2D posiciones[]) const {
    for (int i = 0; i < cantidad_; ++i) {
        const Vector2D p = planetas_[i].posicion;
        const Vector2D fin = posiciones[i];
        const double distanciaSol = distanciaMinima(p, fin);
        if (distanciaSol < LIMITE_ESTRELLA) {
            return {planetas_[i].id, estrella_.id, distanciaSol};
        }
        for (int j = i + 1; j < cantidad_; ++j) {
            const Vector2D otro = planetas_[j].posicion;
            const Vector2D inicioRelativo = {p.x - otro.x, p.y - otro.y};
            const Vector2D finRelativo = {fin.x - posiciones[j].x, fin.y - posiciones[j].y};
            const double distancia = distanciaMinima(inicioRelativo, finRelativo);
            if (distancia < LIMITE_PLANETAS) {
                return {planetas_[i].id, planetas_[j].id, distancia};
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
        if (modulo(planetas_[i].posicion) > limite) {
            planetas_[i].activo = false;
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
        if (planetas_[i].id == id) return planetas_[i].nombre;
    }
    return NOMBRES[id];
}

const int PASOS_ENTRE_REGISTROS = 120;
const char EPOCA_SOLAR[] = "2026-12-03 00:00 TDB";

void guardarEstado(Ejecucion& ejecucion) {
    const Simulador& simulador = ejecucion.simulador;
    if (ejecucion.ultimoPaso == simulador.pasos()) return;

    const CuerpoCeleste* porId[MAX_PLANETAS + 1] = {};
    for (int i = 0; i < simulador.cantidad(); ++i) {
        const CuerpoCeleste& cuerpo = simulador.planeta(i);
        porId[cuerpo.id] = &cuerpo;
    }
    for (int i = 0; i < simulador.cantidadSalidas(); ++i) {
        const CuerpoCeleste& cuerpo = simulador.salida(i);
        porId[cuerpo.id] = &cuerpo;
    }
    for (int id = 1; id <= MAX_PLANETAS; ++id) {
        const CuerpoCeleste* cuerpo = porId[id];
        if (cuerpo == nullptr) continue;
        const Vector2D p = cuerpo->posicion;
        const Vector2D v = cuerpo->velocidad;
        const Vector2D a = cuerpo->aceleracion;
        ejecucion.datos << simulador.tiempo() << ',' << id << ',' << cuerpo->masa << ','
                        << p.x << ',' << p.y << ',' << v.x << ',' << v.y << ','
                        << modulo(v) << ',' << a.x << ',' << a.y << ','
                        << (cuerpo->activo ? "activo" : "salida_del_dominio") << '\n';
    }
    ejecucion.datos.flush();
    ejecucion.ultimoPaso = simulador.pasos();
}

void iniciarEjecucion(Ejecucion& ejecucion, const ConfiguracionSistema& configuracion) {
    ejecucion.simulador.reiniciar(configuracion);
    const Simulador& simulador = ejecucion.simulador;
    fs::create_directories("resultados");
    const string prefijo = simulador.sistemaSolar() ? "sistema_solar_2026-12-03"
        : "semilla_" + to_string(simulador.semilla()) + "_p" + to_string(simulador.cantidad()) + "_completo";
    fs::path carpeta;
    for (int numero = 1; ; ++numero) {
        carpeta = fs::path("resultados") / (prefijo + "_" + to_string(numero));
        if (fs::create_directory(carpeta)) break;
    }
    ejecucion.datos.open(carpeta / "planetas.txt", ios::out | ios::trunc);
    ejecucion.bitacora.open(carpeta / "ejecucion.txt", ios::out | ios::trunc);
    if (!ejecucion.datos || !ejecucion.bitacora) throw runtime_error("No se pudo abrir la carpeta de resultados.");
    ejecucion.datos.exceptions(ios::failbit | ios::badbit);
    ejecucion.bitacora.exceptions(ios::failbit | ios::badbit);
    ejecucion.datos << scientific << setprecision(numeric_limits<double>::max_digits10 - 1);
    ejecucion.bitacora << scientific << setprecision(numeric_limits<double>::max_digits10 - 1);
    ejecucion.ultimoPaso = -1;
    ejecucion.datos << "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,rapidez_m_s,ax_m_s2,ay_m_s2,estado\n";
    ejecucion.bitacora << "semilla=" << simulador.semilla() << "\nplanetas=" << simulador.cantidad()
                       << "\nmodelo=completo\nperfil=" << (simulador.sistemaSolar() ? "sistema_solar" : "manual")
                       << "\npaso_s=" << PASO << "\nmasa_sol_kg=" << simulador.estrella().masa
                       << "\npasos_por_registro=" << PASOS_ENTRE_REGISTROS << '\n';
    if (simulador.sistemaSolar()) {
        ejecucion.bitacora << "epoca_horizons=" << EPOCA_SOLAR
                           << "\ndominio_ua=" << LIMITE_DOMINIO_SOLAR / UA << '\n';
    }
    for (int i = 0; i < simulador.cantidad(); ++i) {
        const CuerpoCeleste& cuerpo = simulador.planeta(i);
        ejecucion.bitacora << "cuerpo=" << cuerpo.id << " categoria=planeta nombre=" << cuerpo.nombre << '\n';
    }
    guardarEstado(ejecucion);
    ejecucion.bitacora.flush();
    if (simulador.sistemaSolar()) cout << "Sistema Solar (" << EPOCA_SOLAR << ')';
    else cout << "Semilla " << simulador.semilla();
    cout << ", resultados en " << carpeta.string() << endl;
}

bool avanzarEjecucion(Ejecucion& ejecucion) {
    Simulador& simulador = ejecucion.simulador;
    if (simulador.detenido()) return false;
    if (!simulador.avanzar()) {
        const Encuentro& encuentro = simulador.encuentro();
        ejecucion.bitacora << "evento=encuentro_cercano ultimo_tiempo_valido_s=" << simulador.tiempo()
                           << " id_1=" << encuentro.id1 << " id_2=" << encuentro.id2
                           << " distancia_minima_estimada_m=" << encuentro.distancia << endl;
        cout << "Encuentro cercano: " << simulador.nombreCuerpo(encuentro.id1) << " y "
             << simulador.nombreCuerpo(encuentro.id2) << ". Tiempo del ultimo estado valido: "
             << simulador.tiempo() << " s." << endl;
        return false;
    }
    for (int i = 0; i < simulador.cantidadSalidas(); ++i) {
        const CuerpoCeleste& cuerpo = simulador.salida(i);
        ejecucion.bitacora << "evento=salida_del_dominio tiempo_s=" << simulador.tiempo()
                           << " id=" << cuerpo.id << " distancia_m=" << modulo(cuerpo.posicion) << endl;
    }
    if (simulador.pasos() % PASOS_ENTRE_REGISTROS == 0 || simulador.cantidadSalidas() > 0
        || simulador.detenido()) guardarEstado(ejecucion);
    return true;
}

void finalizarEjecucion(Ejecucion& ejecucion, const char* motivo) {
    guardarEstado(ejecucion);
    const Simulador& simulador = ejecucion.simulador;
    if (simulador.encuentro().detectado()) motivo = "encuentro_cercano";
    else if (simulador.cantidad() == 0) motivo = "salida_del_dominio";
    ejecucion.bitacora << "fin=" << motivo << " tiempo_s=" << simulador.tiempo() << '\n';
    ejecucion.datos.close();
    ejecucion.bitacora.close();
}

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
    iniciarEjecucion(ejecucion, configuracion);
    for (unsigned i = 0; i < limitePasos && !ejecucion.simulador.detenido(); ++i) {
        avanzarEjecucion(ejecucion);
    }
    const Simulador& simulador = ejecucion.simulador;
    const char* motivo = "limite_de_pasos";
    if (simulador.encuentro().detectado()) motivo = "encuentro_cercano";
    else if (simulador.cantidad() == 0) motivo = "salida_del_dominio";
    finalizarEjecucion(ejecucion, motivo);
    cout << "Fin: " << motivo << ". Pasos completados: " << simulador.pasos() << '\n';
}

#ifndef SIMULADOR_SIN_MAIN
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
#endif
