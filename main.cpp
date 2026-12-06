#include "simulador.hpp"

#ifdef SIMULADOR_CON_SFML
#include "visualizacion.hpp"
#endif

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

const double PI = 3.141592653589793;
const string NOMBRES[] = {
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
    const double x = inicio.x + fraccion * dx;
    const double y = inicio.y + fraccion * dy;
    return sqrt(x * x + y * y);
}

CuerpoCeleste::CuerpoCeleste(int identificador, double masaKg, Vector2D pos,
                             Vector2D vel, const string& nombreVisible)
    : id_(identificador), nombre_(nombreVisible.empty() ? NOMBRES[identificador] : nombreVisible),
      masa_(masaKg), posicion_(pos), velocidad_(vel), activo_(true) {}

void CuerpoCeleste::actualizarMovimiento(Vector2D pos, Vector2D vel, Vector2D acc) {
    posicion_ = pos;
    velocidad_ = vel;
    aceleracion_ = acc;
}

Simulador::Simulador() : planetas_(new CuerpoCeleste[MAX_PLANETAS]) {}
Simulador::~Simulador() { delete[] planetas_; }

struct CuerpoSolar {
    string nombre;
    double masaUMT;
    Vector2D posicionKm;
    Vector2D velocidadKmS;
};

// JPL Horizons, JD 2461377.5 TDB. Centro 500@10, eclíptica J2000.
// Vectores geométricos de los centros de los cuerpos, componentes x e y.
const CuerpoSolar CUERPOS_SOLARES[] = {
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
const int CANTIDAD_SOLAR = 9;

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

bool Simulador::reiniciar(const ConfiguracionSistema& configuracion) {
    if (configuracion.cantidad < 0 || configuracion.cantidad > MAX_PLANETAS ||
        (!configuracion.sistemaSolar && (configuracion.cantidad < 2 || configuracion.cantidad > MAX_PLANETAS_MANUALES))) {
        return false;
    }
    srand(configuracion.semilla);
    double angulos[MAX_PLANETAS];
    Vector2D posiciones[MAX_PLANETAS];
    if (!configuracion.sistemaSolar && !posicionesIniciales(configuracion, angulos, posiciones)) {
        return false;
    }

    semilla_ = configuracion.semilla;
    sistemaSolar_ = configuracion.sistemaSolar;
    cantidad_ = configuracion.cantidad;
    cantidadSalidas_ = 0;
    pasos_ = 0;
    encuentro_ = {};
    errorNumerico_ = false;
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
        return true;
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
        planetas_[i] = CuerpoCeleste(i + 1, planeta.masa, posiciones[i], velocidad);
    }
    actualizarAceleraciones();
    return true;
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
        if (!isfinite(nuevasPosiciones[i].x) || !isfinite(nuevasPosiciones[i].y)) {
            errorNumerico_ = true;
            return false;
        }
    }
    // Se conserva el último estado válido si el nuevo paso cruza un umbral.
    encuentro_ = detectarEncuentro(nuevasPosiciones);
    if (encuentro_.detectado()) {
        return false;
    }

    // Las aceleraciones nuevas usan simultaneamente esas posiciones.
    calcularAceleraciones(nuevasPosiciones, nuevasAceleraciones);
    for (int i = 0; i < cantidad_; ++i) {
        if (!isfinite(nuevasAceleraciones[i].x) || !isfinite(nuevasAceleraciones[i].y)) {
            errorNumerico_ = true;
            return false;
        }
    }
    Vector2D nuevasVelocidades[MAX_PLANETAS];
    for (int i = 0; i < cantidad_; ++i) {
        const CuerpoCeleste& cuerpo = planetas_[i];
        nuevasVelocidades[i] = {
            cuerpo.velocidad().x + 0.5 * (cuerpo.aceleracion().x + nuevasAceleraciones[i].x) * PASO,
            cuerpo.velocidad().y + 0.5 * (cuerpo.aceleracion().y + nuevasAceleraciones[i].y) * PASO
        };
        if (!isfinite(nuevasVelocidades[i].x) || !isfinite(nuevasVelocidades[i].y)) {
            errorNumerico_ = true;
            return false;
        }
    }
    // Guardamos el paso solo cuando todos los resultados son válidos.
    for (int i = 0; i < cantidad_; ++i) {
        planetas_[i].actualizarMovimiento(nuevasPosiciones[i], nuevasVelocidades[i], nuevasAceleraciones[i]);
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

string Simulador::nombreCuerpo(int id) const {
    for (int i = 0; i < cantidad_; ++i) {
        if (planetas_[i].id() == id) return planetas_[i].nombre();
    }
    return NOMBRES[id];
}

const int PASOS_ENTRE_REGISTROS = 120;

void guardarEstado(Ejecucion& ejecucion) {
    const Simulador& simulador = ejecucion.simulador;
    if (ejecucion.ultimoPaso == simulador.pasos()) return;

    // Recorremos los ID para mantener el CSV ordenado incluso si sale un planeta.
    for (int id = 1; id <= MAX_PLANETAS; ++id) {
        const CuerpoCeleste* cuerpo = nullptr;
        for (int i = 0; i < simulador.cantidad(); ++i) {
            if (simulador.planeta(i).id() == id) cuerpo = &simulador.planeta(i);
        }
        for (int i = 0; i < simulador.cantidadSalidas(); ++i) {
            if (simulador.salida(i).id() == id) cuerpo = &simulador.salida(i);
        }
        if (cuerpo == nullptr) continue;
        const Vector2D p = cuerpo->posicion();
        const Vector2D v = cuerpo->velocidad();
        const Vector2D a = cuerpo->aceleracion();
        ejecucion.datos << simulador.tiempo() << ',' << id << ',' << cuerpo->masa() << ','
                        << p.x << ',' << p.y << ',' << v.x << ',' << v.y << ','
                        << modulo(v) << ',' << a.x << ',' << a.y << ','
                        << (cuerpo->activo() ? "activo" : "salida_del_dominio") << '\n';
    }
    ejecucion.datos.flush();
    if (!ejecucion.datos) ejecucion.errorArchivo = true;
    else ejecucion.ultimoPaso = simulador.pasos();
}

bool iniciarEjecucion(Ejecucion& ejecucion, const ConfiguracionSistema& configuracion) {
    if (!ejecucion.simulador.reiniciar(configuracion)) {
        cerr << "No se pudo configurar el sistema planetario.\n";
        return false;
    }
    int numero = 1;
    for (; numero <= 100000; ++numero) {
        ifstream datos("planetas_" + to_string(numero) + ".txt");
        ifstream bitacora("ejecucion_" + to_string(numero) + ".txt");
        if (!datos.is_open() && !bitacora.is_open()) break;
    }
    if (numero > 100000) {
        cerr << "No hay un numero libre para los archivos.\n";
        return false;
    }
    ejecucion.datos.open("planetas_" + to_string(numero) + ".txt", ios::app);
    ejecucion.bitacora.open("ejecucion_" + to_string(numero) + ".txt", ios::app);
    if (!ejecucion.datos || !ejecucion.bitacora) {
        cerr << "No se pudieron abrir los archivos de resultados.\n";
        return false;
    }
    ejecucion.datos << scientific << setprecision(10);
    ejecucion.bitacora << scientific << setprecision(10);
    ejecucion.ultimoPaso = -1;
    ejecucion.errorArchivo = false;
    const Simulador& simulador = ejecucion.simulador;
    ejecucion.datos << "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,rapidez_m_s,ax_m_s2,ay_m_s2,estado\n";
    ejecucion.bitacora << "semilla=" << simulador.semilla()
                       << "\nmasa_estelar_kg=" << simulador.estrella().masa()
                       << "\nplanetas_iniciales=" << simulador.cantidad()
                       << "\npaso_s=" << PASO << '\n';
    guardarEstado(ejecucion);
    if (!ejecucion.bitacora || ejecucion.errorArchivo) {
        cerr << "No se pudieron escribir los datos iniciales.\n";
        return false;
    }
    cout << "Resultados en planetas_" << numero << ".txt y ejecucion_" << numero << ".txt\n";
    return true;
}

void avanzarEjecucion(Ejecucion& ejecucion) {
    Simulador& simulador = ejecucion.simulador;
    if (simulador.detenido() || ejecucion.errorArchivo) return;
    if (!simulador.avanzar()) {
        if (simulador.errorNumerico()) {
            ejecucion.bitacora << "evento=error_numerico tiempo_s=" << simulador.tiempo() << '\n';
            cerr << "Error numerico: se conserva el ultimo estado valido.\n";
        } else if (simulador.encuentro().detectado()) {
            const Encuentro& encuentro = simulador.encuentro();
            ejecucion.bitacora << "evento=encuentro_cercano ultimo_tiempo_valido_s=" << simulador.tiempo()
                               << " id_1=" << encuentro.id1 << " id_2=" << encuentro.id2
                               << " distancia_minima_estimada_m=" << encuentro.distancia << '\n';
            cout << "Encuentro cercano: " << simulador.nombreCuerpo(encuentro.id1) << " y "
                 << simulador.nombreCuerpo(encuentro.id2) << ".\n";
        }
    } else {
        for (int i = 0; i < simulador.cantidadSalidas(); ++i) {
            const CuerpoCeleste& cuerpo = simulador.salida(i);
            ejecucion.bitacora << "evento=salida_del_dominio tiempo_s=" << simulador.tiempo()
                               << " id=" << cuerpo.id() << " distancia_m=" << modulo(cuerpo.posicion()) << '\n';
        }
        if (simulador.pasos() % PASOS_ENTRE_REGISTROS == 0 || simulador.cantidadSalidas() > 0
            || simulador.detenido()) guardarEstado(ejecucion);
    }
    if (!ejecucion.bitacora || !ejecucion.datos) ejecucion.errorArchivo = true;
    if (ejecucion.errorArchivo) cerr << "Error al escribir los resultados.\n";
}

bool finalizarEjecucion(Ejecucion& ejecucion, const string& motivoSolicitado) {
    guardarEstado(ejecucion);
    const Simulador& simulador = ejecucion.simulador;
    string motivo = motivoSolicitado;
    if (ejecucion.errorArchivo) motivo = "error_escritura";
    else if (simulador.errorNumerico()) motivo = "error_numerico";
    else if (simulador.encuentro().detectado()) motivo = "encuentro_cercano";
    else if (simulador.cantidad() == 0) motivo = "salida_del_dominio";
    ejecucion.bitacora << "fin=" << motivo << " tiempo_s=" << simulador.tiempo() << '\n';
    ejecucion.datos.close();
    ejecucion.bitacora.close();
    const bool correcto = !ejecucion.errorArchivo && ejecucion.datos && ejecucion.bitacora;
    cout << "Fin: " << motivo << ". Pasos completados: " << simulador.pasos() << '\n';
    if (!correcto) cerr << "No se pudieron guardar todos los resultados.\n";
    return correcto;
}

bool leerEntero(const string& pregunta, unsigned minimo, unsigned maximo, unsigned& valor) {
    string linea;
    while (true) {
        cout << pregunta;
        if (!getline(cin, linea)) return false;
        istringstream entrada(linea);
        if (linea.find('-') == string::npos && (entrada >> valor) && (entrada >> ws).eof()
            && valor >= minimo && valor <= maximo) return true;
        cout << "Ingrese un entero valido.\n";
    }
}

bool leerNumero(const string& pregunta, double minimo, double maximo, double& valor) {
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

bool configurarPlanetas(ConfiguracionSistema& configuracion) {
    double masaEstelar;
    if (!leerNumero("Masa de la estrella (UMS, 0.5 a 3): ", 0.5, 3.0, masaEstelar)) return false;
    configuracion.masaEstrella = masaEstelar * MASA_SOL;
    unsigned cantidad;
    if (!leerEntero("Cantidad de planetas (2 a 5): ", 2, 5, cantidad)) return false;
    configuracion.cantidad = static_cast<int>(cantidad);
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

void ejecutarSinGraficos(const ConfiguracionSistema& configuracion, unsigned limitePasos) {
    Ejecucion ejecucion;
    if (!iniciarEjecucion(ejecucion, configuracion)) return;
    for (unsigned i = 0; i < limitePasos && !ejecucion.simulador.detenido()
         && !ejecucion.errorArchivo; ++i) {
        avanzarEjecucion(ejecucion);
    }
    finalizarEjecucion(ejecucion, "limite_de_pasos");
}

#ifndef SIMULADOR_SIN_MAIN
int main() {
    while (true) {
        cout << "\n1. Configurar sistema planetario\n"
                "2. Simular el Sistema Solar\n"
                "3. Experimento numerico sin graficos\n"
                "0. Salir\n";
        unsigned opcion;
        if (!leerEntero("Opcion: ", 0, 3, opcion) || opcion == 0) return EXIT_SUCCESS;

        ConfiguracionSistema configuracion;
        configuracion.semilla = static_cast<unsigned>(time(nullptr));
        unsigned pasos = 0;
        unsigned perfil = opcion;
        if (opcion == 3) {
            if (!leerEntero("Semilla: ", 0, 4294967295u, configuracion.semilla)
                || !leerEntero("Cantidad de pasos (0 a 1000000): ", 0, 1000000, pasos)
                || !leerEntero("Sistema: 1 manual, 2 Solar: ", 1, 2, perfil)) return EXIT_SUCCESS;
        }
        if (perfil == 1) {
            if (!configurarPlanetas(configuracion)) return EXIT_SUCCESS;
        } else {
            configuracion.sistemaSolar = true;
            configuracion.masaEstrella = MASA_SOL;
            configuracion.cantidad = MAX_PLANETAS;
        }

        if (opcion == 3) {
            ejecutarSinGraficos(configuracion, pasos);
            continue;
        }
#ifdef SIMULADOR_CON_SFML
        if (!Visualizacion::ejecutar(configuracion)) return EXIT_SUCCESS;
#else
        cout << "Esta compilacion no tiene ventana. Use la opcion 3.\n";
#endif
    }
}
#endif
