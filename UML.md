# UML del simulador consolidado

`+` indica miembros públicos y `-` privados. Los tamaños de arreglos son su capacidad, no el número de planetas activos. La implementación académica está en `main.cpp`; sus declaraciones compartidas están en `simulador.hpp`.

```mermaid
classDiagram
    direction LR
    class Vector2D {
        <<struct>>
        +double x
        +double y
    }
    class PlanetaInicial {
        <<struct>>
        +double masa
        +double distancia
    }
    class ConfiguracionSistema {
        <<struct>>
        +double masaEstrella
        +int cantidad
        +unsigned semilla
        +bool sistemaSolar
        +PlanetaInicial planetas[9]
    }
    class CuerpoCeleste {
        <<struct>>
        +int id
        +const char* nombre
        +double masa
        +Vector2D posicion
        +Vector2D velocidad
        +Vector2D aceleracion
        +bool activo
        +CuerpoCeleste()
        +CuerpoCeleste(identificador, masaKg, pos, vel, nombreVisible)
    }
    class Encuentro {
        <<struct>>
        +int id1
        +int id2
        +double distancia
        +detectado() bool
    }
    class Simulador {
        -CuerpoCeleste* const planetas_
        -CuerpoCeleste estrella_
        -CuerpoCeleste salidas_[9]
        -int cantidad_
        -int cantidadSalidas_
        -unsigned semilla_
        -bool sistemaSolar_
        -long long pasos_
        -Encuentro encuentro_
        +Simulador()
        +~Simulador()
        +reiniciar(configuracion) void
        +avanzar() bool
        +estrella() const CuerpoCeleste&
        +planeta(i) const CuerpoCeleste&
        +salida(i) const CuerpoCeleste&
        +cantidad() int
        +cantidadSalidas() int
        +semilla() unsigned
        +sistemaSolar() bool
        +pasos() long long
        +tiempo() double
        +encuentro() const Encuentro&
        +detenido() bool
        +nombreCuerpo(id) const char*
        -calcularAceleraciones(posiciones, aceleraciones) void
        -actualizarAceleraciones() void
        -detectarEncuentro(posiciones) Encuentro
        -retirarFueraDelDominio() void
    }
    class Ejecucion {
        <<struct>>
        +Simulador simulador
        +std::fstream datos
        +std::fstream bitacora
        +long long ultimoPaso
    }
    class CuerpoSolar {
        <<struct>>
        +const char* nombre
        +double masaUMT
        +Vector2D posicionKm
        +Vector2D velocidadKmS
    }
    class Opciones {
        <<struct>>
        +unsigned semilla
        +unsigned pasos
        +bool sinGraficos
        +bool ayuda
    }
    ConfiguracionSistema "1" *-- "9" PlanetaInicial : arreglo
    CuerpoCeleste "1" *-- "3" Vector2D : estado
    CuerpoSolar "1" *-- "2" Vector2D : datos iniciales
    Simulador "1" *-- "1" CuerpoCeleste : estrella
    Simulador "1" *-- "9" CuerpoCeleste : arreglo dinamico
    Simulador "1" *-- "9" CuerpoCeleste : copias de salidas
    Simulador "1" *-- "1" Encuentro
    Ejecucion "1" *-- "1" Simulador
    Simulador ..> ConfiguracionSistema : reiniciar
    Simulador ..> CuerpoSolar : perfil solar
```

`Simulador` reserva `planetas_` con `new[]` y lo libera con `delete[]`. Su copia y asignación están eliminadas para evitar duplicar el puntero. `CuerpoCeleste` deja sus datos visibles para que la estrella, la física, el CSV y la ventana lean el mismo estado sin una colección de getters y setters. `Ejecucion` agrupa los dos archivos abiertos y el simulador; es una estructura, no una clase de exportación. Las funciones libres `guardarEstado`, `iniciarEjecucion`, `avanzarEjecucion` y `finalizarEjecucion` escriben los resultados y coordinan el avance.

## Visualización

```mermaid
classDiagram
    direction LR
    class Accion {
        <<enumeration>>
        Ninguna
        Cerrar
        Pausa
        Reiniciar
        NuevoSistema
        CambiarVelocidad
    }
    class Entrada {
        <<struct>>
        +Accion accion
        +double velocidad
    }
    class Camara {
        -sf::Vector2f origen_
        -const float escalaBase_
        -float escala_
        +Camara(sistemaSolar)
        +aPixeles(posicion) sf::Vector2f
        +desplazar(diferencia) void
        +factorZoom() float
        +zoom(factor) void
    }
    class Estela {
        -Vector2D puntos_[120]
        -int siguiente_
        -int cantidad_
        -sf::VertexArray linea_
        +Estela()
        +reiniciar() void
        +agregar(posicion) void
        +dibujar(ventana, camara, color) void
    }
    class Ventana {
        -sf::Font fuente_
        -sf::RenderWindow ventana_
        -sf::Text resumen_
        -sf::Text aviso_
        -sf::Text masas_[10]
        -Estela estelas_[9]
        -sf::CircleShape estrella_
        -sf::CircleShape planetas_[9]
        -sf::Clock relojTexto_
        -Camara camara_
        -sf::Vector2i ultimoRaton_
        -bool arrastrando_
        +Ventana(sistemaSolar)
        +procesarEventos() Entrada
        +reiniciar(simulador) void
        +muestrear(simulador) void
        +dibujar(simulador, pausado, velocidad, actualizarResumen) void
        -procesarRaton(evento) void
    }
    class Simulador
    Entrada --> Accion : tipo de accion
    Estela "1" *-- "120" Vector2D : puntos
    Ventana "1" *-- "1" Camara
    Ventana "1" *-- "9" Estela
    Ventana ..> Simulador : consulta para dibujar
    Estela ..> Camara : proyecta puntos
```

`Camara`, `Estela` y `Ventana` están definidos en `visualizacion.cpp`. La función libre `Visualizacion::ejecutar` contiene una `Ventana` y una `Ejecucion`; usa los eventos SFML para pausar, reiniciar, pedir otro sistema o salir. Solo las teclas 1 y 2 seleccionan las velocidades 1× y 100×.
