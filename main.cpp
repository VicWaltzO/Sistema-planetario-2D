// =====================================================
// BIBLIOTECAS Y CONSTANTES
// =====================================================

#include "simulador.hpp"

#ifdef SIMULADOR_CON_SFML
#include "visualizacion.hpp"
#endif

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>


using namespace std;
namespace fs = filesystem;

const double G = 6.67430e-11;
const double MASA_SOL = 1.98847e30;
const double MASA_TIERRA = 5.9722e24;
const double MASA_JUPITER = 1.89813e27;
const double PI = 3.141592653589793;
const double LIMITE_ESTRELLA = 0.06 * UA;
const double LIMITE_PLANETAS = 0.03 * UA;
const double LIMITE_DOMINIO = 15.0 * UA;
const double INTERVALO_REGISTRO_REAL = 0.5;
const int PASOS_ENTRE_REGISTROS = static_cast<int>(PASOS_POR_SEGUNDO_REAL * INTERVALO_REGISTRO_REAL);
const char* const NOMBRES[] = {"Sol", "Mercurio", "Venus", "Tierra", "Marte", "Júpiter"};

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

const char* nombreModelo(Modelo modelo) {
    return modelo == Modelo::Completo ? "completo" : "simplificado";
}

const char* nombreCategoria(Categoria categoria) {
    switch (categoria) {
        case Categoria::Estrella: return "estrella";
        case Categoria::Terrestre: return "terrestre";
        case Categoria::GiganteGaseoso: return "gigante_gaseoso";
    }
    return "";
}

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
    if (modelo_ == Modelo::Simplificado) {
        return;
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
    int activos = 0;
    for (int i = 0; i < cantidad_; ++i) {
        if (modulo(planetas_[i].posicion()) > LIMITE_DOMINIO) {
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

// =====================================================
// CONDICIONES INICIALES DEL SISTEMA SOLAR
// =====================================================

struct OrbitaInicial {
    double masa;
    Categoria categoria;
};

const OrbitaInicial ORBITAS[MAX_PLANETAS] = {
    {3.3010e23, Categoria::Terrestre},
    {4.8673e24, Categoria::Terrestre},
    {MASA_TIERRA, Categoria::Terrestre},
    {6.4171e23, Categoria::Terrestre},
    {MASA_JUPITER, Categoria::GiganteGaseoso}
};

void sortearRadios(unsigned semilla, double radios[]) {
    mt19937 generador(semilla);
    int orden[MAX_PLANETAS] = {0, 1, 2, 3, 4};
    shuffle(orden, orden + MAX_PLANETAS, generador);
    uniform_real_distribution<double> desplazamiento(0.0, 0.25);
    for (int zona = 0; zona < MAX_PLANETAS; ++zona) {
        radios[orden[zona]] = (0.55 + 0.65 * zona + desplazamiento(generador)) * UA;
    }
}

void Simulador::reiniciar(unsigned semilla, int cantidad, Modelo modelo) {
    if (cantidad < 2 || cantidad > MAX_PLANETAS) {
        throw invalid_argument("La cantidad de planetas debe estar entre 2 y 5.");
    }
    semilla_ = semilla;
    modelo_ = modelo;
    cantidad_ = cantidad;
    cantidadSalidas_ = 0;
    pasos_ = 0;
    encuentro_ = {};
    double radios[MAX_PLANETAS];
    sortearRadios(semilla_, radios);
    srand(semilla_);
    estrella_ = CuerpoCeleste(0, Categoria::Estrella, MASA_SOL, {}, {});

    for (int i = 0; i < cantidad_; ++i) {
        const OrbitaInicial& orbita = ORBITAS[i];
        const double radio = radios[i];
        const double angulo = 2.0 * PI * rand() / (static_cast<double>(RAND_MAX) + 1.0);
        // Velocidad tangencial inicial, pero distinta de la circular (8 % a 12 %).
        const double desviacion = 0.08 + 0.04 * static_cast<double>(rand()) / RAND_MAX;
        const double factorOrbital = (rand() % 2 == 0) ? 1.0 - desviacion : 1.0 + desviacion;
        const double rapidez = factorOrbital * sqrt(G * estrella_.masa() / radio);
        const Vector2D radial = {cos(angulo), sin(angulo)};
        const Vector2D tangente = {-radial.y, radial.x};
        planetas_[i] = CuerpoCeleste(i + 1, orbita.categoria, orbita.masa, radial * radio, tangente * rapidez);
    }
    actualizarAceleraciones();
}

// =====================================================
// EXPORTACION CSV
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
    const string prefijo = "semilla_" + to_string(simulador.semilla())
                         + "_p" + to_string(simulador.cantidad()) + "_" + nombreModelo(simulador.modelo());
    for (int numero = 1; ; ++numero) {
        carpeta_ = raiz / (prefijo + "_" + to_string(numero));
        if (fs::create_directory(carpeta_)) {
            break;
        }
    }

    abrirArchivo(datos_, carpeta_ / "planetas.csv");
    datos_ << "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,ax_m_s2,ay_m_s2,estado\n";
    ultimoPaso_ = -1;
    abrirArchivo(bitacora_, carpeta_ / "ejecucion.log");
    bitacora_ << "semilla=" << simulador.semilla() << "\nplanetas=" << simulador.cantidad()
              << "\nmodelo=" << nombreModelo(simulador.modelo()) << "\nperfil=solar\npaso_s=" << PASO
              << "\nmasa_sol_kg=" << simulador.estrella().masa()
              << "\npasos_por_registro=" << PASOS_ENTRE_REGISTROS
              << "\nintervalo_real_objetivo_s=" << INTERVALO_REGISTRO_REAL << '\n';
    for (int i = 0; i < simulador.cantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.planeta(i);
        bitacora_ << "cuerpo=" << planeta.id() << " categoria=" << nombreCategoria(planeta.categoria())
                  << " nombre=" << planeta.nombre() << '\n';
    }
    guardarEstado(simulador);
    bitacora_.flush();
    cout << "Semilla " << simulador.semilla() << ", modelo " << nombreModelo(simulador.modelo())
         << ", resultados en " << carpeta_.string() << endl;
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
    cout << "Encuentro cercano: " << NOMBRES[encuentro.id1] << " y "
         << NOMBRES[encuentro.id2] << ". Tiempo del ultimo estado valido: "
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

void Ejecucion::iniciar(unsigned semilla, int cantidad, Modelo modelo) {
    simulador_.reiniciar(semilla, cantidad, modelo);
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

struct Opciones {
    int planetas = MAX_PLANETAS;
    unsigned semilla = static_cast<unsigned>(time(nullptr));
    Modelo modelo = Modelo::Completo;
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
        } else if (opcion == "--planetas" || opcion == "--semilla" || opcion == "--modelo" || opcion == "--pasos") {
            if (++i == argc) {
                throw invalid_argument("Falta el valor de " + string(opcion));
            }
            const string_view valor = argv[i];
            if (opcion == "--planetas") {
                const unsigned planetas = leerEntero(valor, opcion);
                if (planetas < 2 || planetas > MAX_PLANETAS) {
                    throw invalid_argument("La cantidad de planetas debe estar entre 2 y 5.");
                }
                opciones.planetas = static_cast<int>(planetas);
            } else if (opcion == "--semilla") {
                opciones.semilla = leerEntero(valor, opcion);
            } else if (opcion == "--pasos") {
                opciones.pasos = leerEntero(valor, opcion);
                pasosIndicados = true;
            } else if (valor == "completo" || valor == "simplificado") {
                opciones.modelo = valor == "completo" ? Modelo::Completo : Modelo::Simplificado;
            } else {
                throw invalid_argument("El modelo debe ser completo o simplificado.");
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

void ejecutarSinGraficos(const Opciones& opciones) {
    Ejecucion ejecucion;
    ejecucion.iniciar(opciones.semilla, opciones.planetas, opciones.modelo);
    for (unsigned i = 0; i < opciones.pasos && !ejecucion.simulador().detenido(); ++i) {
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
        const Opciones opciones = leerOpciones(argc, argv);
        if (opciones.ayuda) {
            cout << "Uso: SimuladorGravitatorio [--planetas 2..5] [--semilla N]"
                    " [--modelo completo|simplificado] [--sin-graficos [--pasos N]]\n";
            return EXIT_SUCCESS;
        }
        if (opciones.sinGraficos) {
            ejecutarSinGraficos(opciones);
        } else {


#ifdef SIMULADOR_CON_SFML
            Visualizacion::ejecutar(opciones.semilla, opciones.planetas, opciones.modelo);
#else
            throw invalid_argument("Esta compilacion requiere --sin-graficos.");
#endif
        }
    } catch (const exception& error) {
        cerr << "Error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
