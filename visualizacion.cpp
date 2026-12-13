// Visualizacion SFML desarrollada con asistencia de inteligencia artificial.
#include "visualizacion.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;
namespace fs = filesystem;

namespace Visualizacion {

const unsigned ANCHO = 1200;
const unsigned ALTO = 720;
const int MAX_MUESTRAS = 120;
const int PASOS_POR_MUESTRA = 12;
const float ESCALA_INICIAL = 56.0f;  // Píxeles por UA.
const sf::Color COLORES[] = {{255, 218, 75}, {102, 193, 255}, {250, 98, 102},
                             {104, 214, 148}, {184, 145, 255}, {255, 159, 78},
                             {84, 220, 213}, {246, 140, 203}, {110, 152, 255},
                             {221, 193, 166}, {181, 225, 101}};
const sf::Color FONDO(15, 19, 27);
const sf::Color TEXTO(218, 224, 234);
const sf::Vector2f CENTRO_VENTANA(ANCHO / 2.0f, ALTO / 2.0f);

class Camara {
public:
    explicit Camara(bool sistemaSolar) : escalaBase_(sistemaSolar ? 6.8f : ESCALA_INICIAL),
                                         escala_(escalaBase_) {}

    sf::Vector2f aPixeles(Vector2D posicion) const {
        return origen_ + sf::Vector2f{static_cast<float>(posicion.x / UA) * escala_,
                                     -static_cast<float>(posicion.y / UA) * escala_};
    }

    void desplazar(sf::Vector2i diferencia) { origen_ += sf::Vector2f(diferencia); }
    float factorZoom() const { return escala_ / escalaBase_; }

    void zoom(float factor) {
        const float nuevaEscala = clamp(escala_ * factor, min(escalaBase_, 18.0f), 250.0f);
        origen_ = CENTRO_VENTANA + (origen_ - CENTRO_VENTANA) * (nuevaEscala / escala_);
        escala_ = nuevaEscala;
    }

private:
    sf::Vector2f origen_ = CENTRO_VENTANA;
    const float escalaBase_;
    float escala_;
};

class Estela {
public:
    Estela() : linea_(sf::PrimitiveType::LineStrip, MAX_MUESTRAS) {
        linea_.clear();
    }

    void reiniciar() {
        siguiente_ = 0;
        cantidad_ = 0;
    }

    void agregar(Vector2D posicion) {
        puntos_[siguiente_] = posicion;
        siguiente_ = (siguiente_ + 1) % MAX_MUESTRAS;
        cantidad_ = min(cantidad_ + 1, MAX_MUESTRAS);
    }

    void dibujar(sf::RenderWindow& ventana, const Camara& camara, sf::Color color) {
        if (cantidad_ < 2) {
            return;
        }
        linea_.resize(cantidad_);
        const int primero = (siguiente_ + MAX_MUESTRAS - cantidad_) % MAX_MUESTRAS;
        for (int i = 0; i < cantidad_; ++i) {
            linea_[i].position = camara.aPixeles(puntos_[(primero + i) % MAX_MUESTRAS]);
            linea_[i].color = color;
        }
        ventana.draw(linea_);
    }

private:
    Vector2D puntos_[MAX_MUESTRAS];
    int siguiente_ = 0;
    int cantidad_ = 0;
    sf::VertexArray linea_;
};

void guardarEstelas(Estela estelas[], const Simulador& simulador) {
    for (int i = 0; i < simulador.obtenerCantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.obtenerPlaneta(i);
        estelas[planeta.obtenerId() - 1].agregar(planeta.obtenerPosicion());
    }
}

sf::Font cargarFuente() {
    sf::Font fuente;
    if (const char* ruta = getenv("SIMULADOR_FUENTE")) {
        if (fuente.openFromFile(ruta)) {
            return fuente;
        }
        throw runtime_error("No se pudo abrir la fuente indicada en SIMULADOR_FUENTE.");
    }
#ifdef _WIN32
    if (const char* windows = getenv("WINDIR")) {
        if (fuente.openFromFile(fs::path(windows) / "Fonts" / "segoeui.ttf")) {
            return fuente;
        }
    }
#else
    if (fuente.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        return fuente;
    }
#endif
    throw runtime_error("No se encontro una fuente del sistema. Indique una TTF con SIMULADOR_FUENTE.");
}

const char* estadoVisible(const Simulador& simulador, bool pausado) {
    if (simulador.estaDetenido()) {
        return "Detenido";
    }
    return pausado ? "Pausado" : "Ejecutando";
}

void configurarCirculo(sf::CircleShape& circulo, const CuerpoCeleste& cuerpo) {
    float radio = 5.0f;
    if (cuerpo.obtenerId() == 0) {
        radio = 15.0f;
    } else if (cuerpo.obtenerId() == 5) {
        radio = 9.0f;
    }
    circulo.setRadius(radio);
    circulo.setOrigin({radio, radio});
    circulo.setFillColor(COLORES[cuerpo.obtenerId()]);
}

void dibujarCuerpo(sf::RenderWindow& ventana, sf::CircleShape& circulo,
                   const CuerpoCeleste& cuerpo, const Camara& camara) {
    const float factor = camara.factorZoom();
    circulo.setScale({factor, factor});
    circulo.setPosition(camara.aPixeles(cuerpo.obtenerPosicion()));
    ventana.draw(circulo);
}

void actualizarTexto(sf::Text& resumen, sf::Text masas[], sf::Text& aviso,
                     const Simulador& simulador, bool pausado, double velocidad) {
    char linea[160];
    const string perfil = simulador.esSistemaSolar() ? "Sistema Solar" : "Semilla " + to_string(simulador.obtenerSemilla());
    snprintf(linea, sizeof(linea), "%.2f días   |   %d cuerpos activos   |   %gx   |   %s   |   %s",
             simulador.obtenerTiempo() / DIA, simulador.obtenerCantidad(), velocidad,
             perfil.c_str(), estadoVisible(simulador, pausado));
    resumen.setString(sf::String::fromUtf8(linea, linea + char_traits<char>::length(linea)));

    snprintf(linea, sizeof(linea), "%s    %.3e kg", simulador.obtenerEstrella().obtenerNombre().c_str(), simulador.obtenerEstrella().obtenerMasa());
    masas[0].setString(linea);
    for (int i = 0; i < simulador.obtenerCantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.obtenerPlaneta(i);
        snprintf(linea, sizeof(linea), "%s    %.3e kg", planeta.obtenerNombre().c_str(), planeta.obtenerMasa());
        masas[i + 1].setString(sf::String::fromUtf8(linea, linea + char_traits<char>::length(linea)));
        masas[i + 1].setFillColor(COLORES[planeta.obtenerId()]);
    }

    const Encuentro& encuentro = simulador.obtenerEncuentro();
    if (encuentro.detectado()) {
        snprintf(linea, sizeof(linea), "Encuentro cercano: %s y %s.",
                 simulador.nombreCuerpo(encuentro.id1).c_str(), simulador.nombreCuerpo(encuentro.id2).c_str());
    } else if (simulador.estaDetenido()) {
        snprintf(linea, sizeof(linea), "%s", "Todos los cuerpos salieron del dominio.");
    } else {
        linea[0] = '\0';
    }
    aviso.setString(sf::String::fromUtf8(linea, linea + char_traits<char>::length(linea)));
}

class Ventana {
public:
    explicit Ventana(bool sistemaSolar);
    Entrada procesarEventos();
    void reiniciar(const Simulador& simulador);
    void muestrear(const Simulador& simulador);
    void dibujar(const Simulador& simulador, bool pausado, double velocidad, bool actualizarResumen);

private:
    void procesarRaton(const sf::Event& evento);

    sf::Font fuente_ = cargarFuente();
    sf::RenderWindow ventana_;
    sf::Text resumen_{fuente_, "", 18};
    sf::Text aviso_{fuente_, "", 17};
    sf::Text masas_[MAX_PLANETAS + 1] = {{fuente_, "", 16}, {fuente_, "", 16}, {fuente_, "", 16},
                                       {fuente_, "", 16}, {fuente_, "", 16}, {fuente_, "", 16},
                                       {fuente_, "", 16}, {fuente_, "", 16}, {fuente_, "", 16},
                                       {fuente_, "", 16}};
    Estela estelas_[MAX_PLANETAS];
    sf::CircleShape estrella_;
    sf::CircleShape planetas_[MAX_PLANETAS];
    sf::Clock relojTexto_;
    Camara camara_;
    sf::Vector2i ultimoRaton_;
    bool arrastrando_ = false;
};

Ventana::Ventana(bool sistemaSolar)
    : ventana_(sf::VideoMode({ANCHO, ALTO}), "Simulador Gravitatorio Planetario 2D",
               sf::Style::Titlebar | sf::Style::Close),
      camara_(sistemaSolar) {
    if (!ventana_.isOpen()) {
        throw runtime_error("No se pudo abrir la ventana de SFML.");
    }
    ventana_.setFramerateLimit(60);
    ventana_.setKeyRepeatEnabled(false);
    resumen_.setPosition({24.0f, 20.0f});
    resumen_.setFillColor(TEXTO);
    aviso_.setPosition({24.0f, 52.0f});
    aviso_.setFillColor(COLORES[0]);
    for (int i = 0; i <= MAX_PLANETAS; ++i) {
        masas_[i].setPosition({ANCHO - 220.0f, 22.0f + 25.0f * static_cast<float>(i)});
    }
    masas_[0].setFillColor(COLORES[0]);
}

void Ventana::procesarRaton(const sf::Event& evento) {
    if (const auto* pulsacion = evento.getIf<sf::Event::MouseButtonPressed>()) {
        if (pulsacion->button == sf::Mouse::Button::Left) {
            ultimoRaton_ = pulsacion->position;
            arrastrando_ = true;
        }
    } else if (const auto* liberacion = evento.getIf<sf::Event::MouseButtonReleased>()) {
        if (liberacion->button == sf::Mouse::Button::Left) {
            arrastrando_ = false;
        }
    } else if (evento.is<sf::Event::FocusLost>() || evento.is<sf::Event::MouseLeft>()) {
        arrastrando_ = false;
    } else if (const auto* movimiento = evento.getIf<sf::Event::MouseMoved>()) {
        if (arrastrando_) {
            camara_.desplazar(movimiento->position - ultimoRaton_);
            ultimoRaton_ = movimiento->position;
        }
    }
}

Entrada Ventana::procesarEventos() {
    while (const auto evento = ventana_.pollEvent()) {
        if (evento->is<sf::Event::Closed>()) {
            return {Accion::Cerrar};
        }
        const auto* tecla = evento->getIf<sf::Event::KeyPressed>();
        if (tecla == nullptr) {
            procesarRaton(*evento);
            continue;
        }
        using Tecla = sf::Keyboard::Key;
        switch (tecla->code) {
            case Tecla::Escape: return {Accion::Cerrar};
            case Tecla::S: return {Accion::Cerrar};
            case Tecla::Space: return {Accion::Pausa};
            case Tecla::R: return {Accion::Reiniciar};
            case Tecla::N: return {Accion::NuevoSistema};
            case Tecla::Num1: return {Accion::CambiarVelocidad, 1.0};
            case Tecla::Num2: return {Accion::CambiarVelocidad, 100.0};
            case Tecla::Q: camara_.zoom(1.0f / 1.2f); break;
            case Tecla::E: camara_.zoom(1.2f); break;
            default: break;
        }
    }
    return {};
}

void Ventana::reiniciar(const Simulador& simulador) {
    for (Estela& estela : estelas_) {
        estela.reiniciar();
    }
    configurarCirculo(estrella_, simulador.obtenerEstrella());
    for (int i = 0; i < simulador.obtenerCantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.obtenerPlaneta(i);
        configurarCirculo(planetas_[planeta.obtenerId() - 1], planeta);
    }
    muestrear(simulador);
}

void Ventana::muestrear(const Simulador& simulador) {
    if (simulador.obtenerPasos() % PASOS_POR_MUESTRA == 0) {
        guardarEstelas(estelas_, simulador);
    }
}

void Ventana::dibujar(const Simulador& simulador, bool pausado, double velocidad, bool actualizarResumen) {
    if (actualizarResumen || (!pausado && !simulador.estaDetenido() && relojTexto_.getElapsedTime().asMilliseconds() >= 100)) {
        actualizarTexto(resumen_, masas_, aviso_, simulador, pausado, velocidad);
        relojTexto_.restart();
    }

    ventana_.clear(FONDO);
    for (int i = 0; i < simulador.obtenerCantidad(); ++i) {
        const int id = simulador.obtenerPlaneta(i).obtenerId();
        estelas_[id - 1].dibujar(ventana_, camara_, COLORES[id]);
    }
    dibujarCuerpo(ventana_, estrella_, simulador.obtenerEstrella(), camara_);
    for (int i = 0; i < simulador.obtenerCantidad(); ++i) {
        const CuerpoCeleste& planeta = simulador.obtenerPlaneta(i);
        dibujarCuerpo(ventana_, planetas_[planeta.obtenerId() - 1], planeta, camara_);
    }
    ventana_.draw(resumen_);
    for (int i = 0; i <= simulador.obtenerCantidad(); ++i) {
        ventana_.draw(masas_[i]);
    }
    ventana_.draw(aviso_);
    ventana_.display();
}

}  // namespace Visualizacion

bool Visualizacion::ejecutar(const ConfiguracionSistema& configuracion) {
    Ventana ventana(configuracion.sistemaSolar);
    Ejecucion ejecucion;
    if (!iniciarEjecucion(ejecucion, configuracion)) return true;
    const Simulador& simulador = ejecucion.simulador;
    ventana.reiniciar(simulador);

    auto instanteAnterior = chrono::steady_clock::now();
    double acumulador = 0.0;
    double velocidad = 1.0;
    bool pausado = false;
    bool actualizarResumen = true;

    while (true) {
        const double pasosPorSegundo = PASOS_POR_SEGUNDO_REAL * velocidad;
        const int maxPasosPorFotograma = max(256, static_cast<int>(pasosPorSegundo / 25.0));
        const auto instante = chrono::steady_clock::now();
        const double segundos = chrono::duration<double>(instante - instanteAnterior).count();
        instanteAnterior = instante;
        if (!pausado && !simulador.estaDetenido()) {
            // Una suspensión larga no deja una cola prolongada de pasos pendientes.
            acumulador = min(acumulador + segundos * pasosPorSegundo,
                             2.0 * maxPasosPorFotograma);
        }

        const Entrada entrada = ventana.procesarEventos();
        if (entrada.accion != Accion::Ninguna) {
            if (entrada.accion == Accion::Cerrar || entrada.accion == Accion::NuevoSistema) {
                const bool nuevoSistema = entrada.accion == Accion::NuevoSistema;
                finalizarEjecucion(ejecucion, nuevoSistema ? "nuevo_sistema" : "cierre_normal");
                return nuevoSistema;
            }
            if (entrada.accion == Accion::Pausa) {
                if (!simulador.estaDetenido()) {
                    pausado = !pausado;
                    cout << (pausado ? "Simulacion pausada.\n" : "Simulacion reanudada.\n") << flush;
                }
            } else if (entrada.accion == Accion::Reiniciar) {
                finalizarEjecucion(ejecucion, "reinicio");
                if (!iniciarEjecucion(ejecucion, configuracion)) return true;
                ventana.reiniciar(simulador);
                pausado = false;
                acumulador = 0.0;
                instanteAnterior = chrono::steady_clock::now();
            } else if (entrada.accion == Accion::CambiarVelocidad) {
                velocidad = entrada.velocidad;
                cout << "Velocidad " << velocidad << "x.\n" << flush;
            }
            actualizarResumen = true;
        }

        if (!pausado && !simulador.estaDetenido() && ejecucion.datos && ejecucion.bitacora) {
            for (int i = 0; i < maxPasosPorFotograma && acumulador >= 1.0 && !simulador.estaDetenido()
                 && ejecucion.datos && ejecucion.bitacora; ++i) {
                const long long pasoAnterior = simulador.obtenerPasos();
                avanzarEjecucion(ejecucion);
                if (simulador.obtenerPasos() != pasoAnterior) ventana.muestrear(simulador);
                acumulador -= 1.0;
                actualizarResumen = actualizarResumen || simulador.estaDetenido() || simulador.obtenerCantidadSalidas() > 0;
            }
        }
        if (!ejecucion.datos || !ejecucion.bitacora) {
            finalizarEjecucion(ejecucion, "error_escritura");
            return true;
        }
        ventana.dibujar(simulador, pausado, velocidad, actualizarResumen);
        actualizarResumen = false;
    }
}
