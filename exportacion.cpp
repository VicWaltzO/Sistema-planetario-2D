#include "exportacion.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace std;
namespace fs = filesystem;

const char EPOCA_SOLAR[] = "2026-12-03 00:00 TDB";
const int PASOS_ENTRE_REGISTROS = 120;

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
