#pragma once

#include "simulador.hpp"

#include <functional>

namespace Visualizacion {
enum class Accion { Ninguna, Cerrar, Pausa, Reiniciar, NuevoSistema, CambiarVelocidad };

struct Entrada {
    Accion accion = Accion::Ninguna;
    double velocidad = 1.0;
};

bool ejecutar(const ConfiguracionSistema& configuracion, const std::function<Entrada()>& leerTerminal);
}
