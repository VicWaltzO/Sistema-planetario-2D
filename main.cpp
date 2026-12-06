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
    double dx = fin.x - inicio.x;
    double dy = fin.y - inicio.y;
    double longitud2 = dx * dx + dy * dy;
    double fraccion = 0.0;
    if (longitud2 > 0.0) fraccion = -(inicio.x * dx + inicio.y * dy) / longitud2;
    if (fraccion < 0.0) fraccion = 0.0;
    if (fraccion > 1.0) fraccion = 1.0;
    double x = inicio.x + fraccion * dx;
    double y = inicio.y + fraccion * dy;
    return sqrt(x * x + y * y);
}

CuerpoCeleste::CuerpoCeleste() {
    id = 0;
    nombre = "";
    masa = 0.0;
    posicion = {0.0, 0.0};
    velocidad = {0.0, 0.0};
    aceleracion = {0.0, 0.0};
    activo = false;
}

CuerpoCeleste::CuerpoCeleste(int id, double masa, Vector2D posicion,
                             Vector2D velocidad, const string& nombre) {
    this->id = id;
    if (nombre.empty()) {
        this->nombre = NOMBRES[id];
    } else {
        this->nombre = nombre;
    }
    this->masa = masa;
    this->posicion = posicion;
    this->velocidad = velocidad;
    this->aceleracion = {0.0, 0.0};
    this->activo = true;
}

void CuerpoCeleste::actualizarMovimiento(Vector2D posicion, Vector2D velocidad,
                                          Vector2D aceleracion) {
    this->posicion = posicion;
    this->velocidad = velocidad;
    this->aceleracion = aceleracion;
}

Simulador::Simulador() {
    planetas = new CuerpoCeleste[MAX_PLANETAS];
    cantidad = 0;
    cantidadSalidas = 0;
    semilla = 0;
    sistemaSolar = false;
    pasos = 0;
    encuentro = {};
}

Simulador::~Simulador() {
    delete[] planetas;
}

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
double aleatorio01() { return double(rand()) / RAND_MAX; }

bool posicionesIniciales(const ConfiguracionSistema& configuracion,
                         double angulos[], Vector2D posiciones[]) {
    for (int intento = 0; intento < 1000; ++intento) {
        bool separados = true;
        for (int i = 0; i < configuracion.cantidad; ++i) {
            double radio = configuracion.planetas[i].distancia;
            angulos[i] = 2.0 * PI * aleatorio01();
            posiciones[i] = {radio * cos(angulos[i]), radio * sin(angulos[i])};
            for (int j = 0; j < i; ++j) {
                double dx = posiciones[i].x - posiciones[j].x;
                double dy = posiciones[i].y - posiciones[j].y;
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

    semilla = configuracion.semilla;
    sistemaSolar = configuracion.sistemaSolar;
    cantidad = configuracion.cantidad;
    cantidadSalidas = 0;
    pasos = 0;
    encuentro = {};
    estrella = CuerpoCeleste(0, configuracion.masaEstrella, {}, {});

    if (sistemaSolar) {
        cantidad = CANTIDAD_SOLAR;
        for (int i = 0; i < cantidad; ++i) {
            const CuerpoSolar& cuerpo = CUERPOS_SOLARES[i];
            planetas[i] = CuerpoCeleste(i + 1, cuerpo.masaUMT * MASA_TIERRA,
                                       {cuerpo.posicionKm.x * 1000.0, cuerpo.posicionKm.y * 1000.0},
                                       {cuerpo.velocidadKmS.x * 1000.0, cuerpo.velocidadKmS.y * 1000.0},
                                       cuerpo.nombre);
        }
        actualizarAceleraciones();
        return true;
    }

    // La rapidez inicial es kepleriana; la evolucion posterior incluye perturbaciones mutuas.
    for (int i = 0; i < cantidad; ++i) {
        const PlanetaInicial& planeta = configuracion.planetas[i];
        double radio = planeta.distancia;
        double angulo = angulos[i];
        double excentricidad = 0.02 + 0.06 * aleatorio01();
        double signo;
        if (rand() % 2 == 0) {
            signo = -1.0;
        } else {
            signo = 1.0;
        }
        double rapidez = sqrt(G * estrella.obtenerMasa() * (1.0 + signo * excentricidad) / radio);
        Vector2D velocidad = {-sin(angulo) * rapidez, cos(angulo) * rapidez};
        planetas[i] = CuerpoCeleste(i + 1, planeta.masa, posiciones[i], velocidad);
    }
    actualizarAceleraciones();
    return true;
}

void Simulador::calcularAceleraciones(const Vector2D posiciones[], Vector2D aceleraciones[]) const {
    for (int i = 0; i < cantidad; ++i) {
        double x = posiciones[i].x;
        double y = posiciones[i].y;
        double distancia2 = x * x + y * y;
        double factor = -G * estrella.obtenerMasa() / (distancia2 * sqrt(distancia2));
        aceleraciones[i] = {factor * x, factor * y};
    }
    for (int i = 0; i < cantidad; ++i) {
        for (int j = i + 1; j < cantidad; ++j) {
            double dx = posiciones[j].x - posiciones[i].x;
            double dy = posiciones[j].y - posiciones[i].y;
            double distancia2 = dx * dx + dy * dy;
            double factor = G / (distancia2 * sqrt(distancia2));
            aceleraciones[i].x += factor * planetas[j].obtenerMasa() * dx;
            aceleraciones[i].y += factor * planetas[j].obtenerMasa() * dy;
            aceleraciones[j].x -= factor * planetas[i].obtenerMasa() * dx;
            aceleraciones[j].y -= factor * planetas[i].obtenerMasa() * dy;
        }
    }
}

void Simulador::actualizarAceleraciones() {
    Vector2D posiciones[MAX_PLANETAS];
    Vector2D aceleraciones[MAX_PLANETAS];
    for (int i = 0; i < cantidad; ++i) {
        posiciones[i] = planetas[i].obtenerPosicion();
    }
    calcularAceleraciones(posiciones, aceleraciones);
    for (int i = 0; i < cantidad; ++i) {
        planetas[i].actualizarAceleracion(aceleraciones[i]);
    }
}

bool Simulador::avanzar() {
    cantidadSalidas = 0;
    if (estaDetenido()) {
        return false;
    }

    // Primero se obtienen todas las posiciones nuevas.
    Vector2D nuevasPosiciones[MAX_PLANETAS];
    Vector2D nuevasAceleraciones[MAX_PLANETAS];
    for (int i = 0; i < cantidad; ++i) {
        CuerpoCeleste& cuerpo = planetas[i];
        nuevasPosiciones[i].x = cuerpo.obtenerPosicion().x + cuerpo.obtenerVelocidad().x * PASO
                               + 0.5 * cuerpo.obtenerAceleracion().x * PASO * PASO;
        nuevasPosiciones[i].y = cuerpo.obtenerPosicion().y + cuerpo.obtenerVelocidad().y * PASO
                               + 0.5 * cuerpo.obtenerAceleracion().y * PASO * PASO;
    }
    // Se conserva el último estado válido si el nuevo paso cruza un umbral.
    encuentro = detectarEncuentro(nuevasPosiciones);
    if (encuentro.detectado()) {
        return false;
    }

    // Las aceleraciones nuevas usan simultaneamente esas posiciones.
    calcularAceleraciones(nuevasPosiciones, nuevasAceleraciones);
    for (int i = 0; i < cantidad; ++i) {
        CuerpoCeleste& cuerpo = planetas[i];
        Vector2D velocidad = {
            cuerpo.obtenerVelocidad().x + 0.5 * (cuerpo.obtenerAceleracion().x + nuevasAceleraciones[i].x) * PASO,
            cuerpo.obtenerVelocidad().y + 0.5 * (cuerpo.obtenerAceleracion().y + nuevasAceleraciones[i].y) * PASO
        };
        cuerpo.actualizarMovimiento(nuevasPosiciones[i], velocidad, nuevasAceleraciones[i]);
    }
    ++pasos;
    retirarFueraDelDominio();
    return true;
}

Encuentro Simulador::detectarEncuentro(const Vector2D posiciones[]) const {
    for (int i = 0; i < cantidad; ++i) {
        Vector2D p = planetas[i].obtenerPosicion();
        Vector2D fin = posiciones[i];
        double distanciaSol = distanciaMinima(p, fin);
        if (distanciaSol < LIMITE_ESTRELLA) {
            return {planetas[i].obtenerId(), estrella.obtenerId(), distanciaSol};
        }
        for (int j = i + 1; j < cantidad; ++j) {
            Vector2D otro = planetas[j].obtenerPosicion();
            Vector2D inicioRelativo = {p.x - otro.x, p.y - otro.y};
            Vector2D finRelativo = {fin.x - posiciones[j].x, fin.y - posiciones[j].y};
            double distancia = distanciaMinima(inicioRelativo, finRelativo);
            if (distancia < LIMITE_PLANETAS) {
                return {planetas[i].obtenerId(), planetas[j].obtenerId(), distancia};
            }
        }
    }
    return {};
}

void Simulador::retirarFueraDelDominio() {
    double limite;
    if (sistemaSolar) {
        limite = LIMITE_DOMINIO_SOLAR;
    } else {
        limite = LIMITE_DOMINIO;
    }
    int activos = 0;
    // Conservamos una copia de cada planeta que cruza el dominio para exportarla.
    for (int i = 0; i < cantidad; ++i) {
        if (modulo(planetas[i].obtenerPosicion()) > limite) {
            planetas[i].desactivar();
            salidas[cantidadSalidas++] = planetas[i];
        } else {
            planetas[activos++] = planetas[i];
        }
    }
    cantidad = activos;
    if (cantidadSalidas > 0 && cantidad > 0) {
        // El siguiente paso comienza con la gravedad del conjunto aún activo.
        actualizarAceleraciones();
    }
}

string Simulador::nombreCuerpo(int id) const {
    for (int i = 0; i < cantidad; ++i) {
        if (planetas[i].obtenerId() == id) return planetas[i].obtenerNombre();
    }
    return NOMBRES[id];
}

const int PASOS_ENTRE_REGISTROS = 120;

void guardarEstado(Ejecucion& ejecucion) {
    Simulador& simulador = ejecucion.simulador;
    if (ejecucion.ultimoPaso == simulador.obtenerPasos()) return;

    // Guardamos los planetas activos y los que salieron durante este paso.
    for (int i = 0; i < simulador.obtenerCantidad() + simulador.obtenerCantidadSalidas(); ++i) {
        const CuerpoCeleste* cuerpo;
        if (i < simulador.obtenerCantidad()) cuerpo = &simulador.obtenerPlaneta(i);
        else cuerpo = &simulador.obtenerSalida(i - simulador.obtenerCantidad());
        Vector2D p = cuerpo->obtenerPosicion();
        Vector2D v = cuerpo->obtenerVelocidad();
        Vector2D a = cuerpo->obtenerAceleracion();
        ejecucion.datos << simulador.obtenerTiempo() << ',' << cuerpo->obtenerId() << ',' << cuerpo->obtenerMasa() << ','
                        << p.x << ',' << p.y << ',' << v.x << ',' << v.y << ','
                        << modulo(v) << ',' << a.x << ',' << a.y << ',';
        if (cuerpo->estaActivo()) {
            ejecucion.datos << "activo\n";
        } else {
            ejecucion.datos << "salida_del_dominio\n";
        }
    }
    ejecucion.datos.flush();
    if (ejecucion.datos) ejecucion.ultimoPaso = simulador.obtenerPasos();
}

bool iniciarEjecucion(Ejecucion& ejecucion, const ConfiguracionSistema& configuracion) {
    if (!ejecucion.simulador.reiniciar(configuracion)) {
        cerr << "No se pudo configurar el sistema planetario.\n";
        return false;
    }
    int numero = 1;
    while (true) {
        ifstream datos("planetas_" + to_string(numero) + ".txt");
        ifstream bitacora("ejecucion_" + to_string(numero) + ".txt");
        if (!datos.is_open() && !bitacora.is_open()) break;
        ++numero;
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
    Simulador& simulador = ejecucion.simulador;
    ejecucion.datos << "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,rapidez_m_s,ax_m_s2,ay_m_s2,estado\n";
    ejecucion.bitacora << "semilla=" << simulador.obtenerSemilla()
                       << "\nmasa_estelar_kg=" << simulador.obtenerEstrella().obtenerMasa()
                       << "\nplanetas_iniciales=" << simulador.obtenerCantidad()
                       << "\npaso_s=" << PASO << '\n';
    guardarEstado(ejecucion);
    if (!ejecucion.bitacora || !ejecucion.datos) {
        cerr << "No se pudieron escribir los datos iniciales.\n";
        return false;
    }
    cout << "Resultados en planetas_" << numero << ".txt y ejecucion_" << numero << ".txt\n";
    return true;
}

void avanzarEjecucion(Ejecucion& ejecucion) {
    Simulador& simulador = ejecucion.simulador;
    if (simulador.estaDetenido() || !ejecucion.datos || !ejecucion.bitacora) return;
    if (!simulador.avanzar()) {
        const Encuentro& encuentro = simulador.obtenerEncuentro();
        ejecucion.bitacora << "evento=encuentro_cercano ultimo_tiempo_valido_s=" << simulador.obtenerTiempo()
                           << " id_1=" << encuentro.id1 << " id_2=" << encuentro.id2
                           << " distancia_minima_estimada_m=" << encuentro.distancia << '\n';
        cout << "Encuentro cercano: " << simulador.nombreCuerpo(encuentro.id1) << " y "
             << simulador.nombreCuerpo(encuentro.id2) << ".\n";
    } else {
        for (int i = 0; i < simulador.obtenerCantidadSalidas(); ++i) {
            const CuerpoCeleste& cuerpo = simulador.obtenerSalida(i);
            ejecucion.bitacora << "evento=salida_del_dominio tiempo_s=" << simulador.obtenerTiempo()
                               << " id=" << cuerpo.obtenerId() << " distancia_m=" << modulo(cuerpo.obtenerPosicion()) << '\n';
        }
        if (simulador.obtenerPasos() % PASOS_ENTRE_REGISTROS == 0 || simulador.obtenerCantidadSalidas() > 0
            || simulador.estaDetenido()) guardarEstado(ejecucion);
    }
}

void finalizarEjecucion(Ejecucion& ejecucion, const string& motivoSolicitado) {
    guardarEstado(ejecucion);
    Simulador& simulador = ejecucion.simulador;
    string motivo = motivoSolicitado;
    if (!ejecucion.datos || !ejecucion.bitacora) motivo = "error_escritura";
    else if (simulador.obtenerEncuentro().detectado()) motivo = "encuentro_cercano";
    else if (simulador.obtenerCantidad() == 0) motivo = "salida_del_dominio";
    ejecucion.bitacora << "fin=" << motivo << " tiempo_s=" << simulador.obtenerTiempo() << '\n';
    ejecucion.datos.close();
    ejecucion.bitacora.close();
    cout << "Fin: " << motivo << ". Pasos completados: " << simulador.obtenerPasos() << '\n';
    if (!ejecucion.datos || !ejecucion.bitacora) cerr << "No se pudieron guardar todos los resultados.\n";
}

bool leerEntero(const string& pregunta, unsigned minimo, unsigned maximo, unsigned& valor) {
    while (true) {
        cout << pregunta;
        long long numero;
        cin >> numero;
        bool fallo = cin.fail();
        if (fallo && cin.eof()) return false;
        cin.clear();
        string resto;
        getline(cin, resto);
        if (!fallo && numero >= minimo && numero <= maximo) {
            valor = (unsigned) numero;
            return true;
        }
        cout << "Ingrese un entero valido.\n";
    }
}

bool leerNumero(const string& pregunta, double minimo, double maximo, double& valor) {
    while (true) {
        cout << pregunta;
        double numero;
        cin >> numero;
        bool fallo = cin.fail();
        if (fallo && cin.eof()) return false;
        cin.clear();
        string resto;
        getline(cin, resto);
        if (!fallo && isfinite(numero) && numero >= minimo && numero <= maximo) {
            valor = numero;
            return true;
        }
        cout << "Valor invalido. Rango: " << minimo << " a " << maximo << ".\n";
    }
}

bool configurarPlanetas(ConfiguracionSistema& configuracion) {
    double masaEstelar;
    if (!leerNumero("Masa de la estrella (UMS, 0.5 a 3): ", 0.5, 3.0, masaEstelar)) return false;
    configuracion.masaEstrella = masaEstelar * MASA_SOL;
    unsigned cantidad;
    if (!leerEntero("Cantidad de planetas (2 a 5): ", 2, 5, cantidad)) return false;
    configuracion.cantidad = (int) cantidad;
    for (int i = 0; i < configuracion.cantidad; ++i) {
        double masa, radio;
        string numero = to_string(i + 1);
        if (!leerNumero("Masa del planeta " + numero + " (UMT, 0 a 150): ", 0, 150, masa)
            || !leerNumero("Distancia del planeta " + numero + " (UA, 0.2 a 5): ", 0.2, 5, radio)) return false;
        configuracion.planetas[i] = {masa * MASA_TIERRA, radio * UA};
    }
    return true;
}

void ejecutarSinGraficos(const ConfiguracionSistema& configuracion, unsigned limitePasos) {
    Ejecucion ejecucion;
    if (!iniciarEjecucion(ejecucion, configuracion)) return;
    for (unsigned i = 0; i < limitePasos && !ejecucion.simulador.estaDetenido()
         && ejecucion.datos && ejecucion.bitacora; ++i) {
        avanzarEjecucion(ejecucion);
    }
    finalizarEjecucion(ejecucion, "limite_de_pasos");
}

#ifndef SIMULADOR_SIN_MAIN
int main() {
    unsigned opcion = 0;
    do {
        cout << "\n1. Configurar sistema planetario\n"
                "2. Simular el Sistema Solar\n"
                "3. Experimento numerico sin graficos\n"
                "0. Salir\n";
        if (!leerEntero("Opcion: ", 0, 3, opcion)) return 0;
        if (opcion == 0) break;

        ConfiguracionSistema configuracion;
        configuracion.semilla = (unsigned) time(nullptr);
        unsigned pasos = 0;
        unsigned perfil = 0;
        switch (opcion) {
            case 1:
                perfil = 1;
                break;
            case 2:
                perfil = 2;
                break;
            case 3:
                if (!leerEntero("Semilla: ", 0, 4294967295u, configuracion.semilla)
                    || !leerEntero("Cantidad de pasos (0 a 1000000): ", 0, 1000000, pasos)
                    || !leerEntero("Sistema: 1 manual, 2 Solar: ", 1, 2, perfil)) return 0;
                break;
        }
        if (perfil == 1) {
            if (!configurarPlanetas(configuracion)) return 0;
        } else {
            configuracion.sistemaSolar = true;
            configuracion.masaEstrella = MASA_SOL;
            configuracion.cantidad = MAX_PLANETAS;
        }

        if (opcion == 3) {
            ejecutarSinGraficos(configuracion, pasos);
        } else {
#ifdef SIMULADOR_CON_SFML
            if (!Visualizacion::ejecutar(configuracion)) return 0;
#else
            cout << "Esta compilacion no tiene ventana. Use la opcion 3.\n";
#endif
        }
    } while (opcion != 0);
    return 0;
}
#endif
