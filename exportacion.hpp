#pragma once

#include "simulador.hpp"

#include <filesystem>
#include <fstream>

class Exportacion {
public:
    void iniciar(const Simulador& simulador);
    void guardarEstado(const Simulador& simulador);
    void registrarSalida(const CuerpoCeleste& cuerpo, long long paso);
    void registrarEncuentro(const Simulador& simulador);
    void finalizar(const Simulador& simulador, const char* motivo);

private:
    void guardarCuerpo(const CuerpoCeleste& cuerpo, long long paso);

    std::filesystem::path carpeta_;
    std::fstream datos_;
    std::fstream bitacora_;
    long long ultimoPaso_ = -1;
};

// Coordina los pasos físicos y cuándo se guardan sus resultados.
class Ejecucion {
public:
    void iniciar(const ConfiguracionSistema& configuracion);
    bool avanzar();
    void finalizar(const char* motivo);
    const Simulador& simulador() const { return simulador_; }

private:
    Simulador simulador_;
    Exportacion exportacion_;
};
