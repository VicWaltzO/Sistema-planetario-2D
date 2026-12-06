# UML del simulador definitivo

El motor está en `fisica.cpp` y `simulador.hpp`; el menú y `main()` están en `main.cpp`; la ventana permanece en `visualizacion.cpp` y `visualizacion.hpp`.

```mermaid
classDiagram
    direction LR
    class Vector2D {
        <<struct>>
        +x : double
        +y : double
    }
    class PlanetaInicial {
        <<struct>>
        +masa : double
        +distancia : double
    }
    class ConfiguracionSistema {
        <<struct>>
        +masaEstrella : double
        +cantidad : int
        +semilla : unsigned
        +sistemaSolar : bool
        +planetas[9] : PlanetaInicial
    }
    class CuerpoCeleste {
        -id_ : int
        -masa_ : double
        -posicion_ : Vector2D
        -velocidad_ : Vector2D
        -aceleracion_ : Vector2D
        -activo_ : bool
        +CuerpoCeleste(...)
        +posicion() Vector2D
        +velocidad() Vector2D
        +aceleracion() Vector2D
    }
    class Simulador {
        -estrella_ : CuerpoCeleste
        -planetas_ : CuerpoCeleste*
        -cantidad_ : int
        -pasos_ : long long
        +Simulador()
        +~Simulador()
        +reiniciar(configuracion) void
        +avanzar() bool
        -calcularAceleraciones(posiciones, aceleraciones) void
        -detectarEncuentro(posiciones) Encuentro
        -retirarFueraDelDominio() void
    }
    class Exportacion {
        -datos_ : fstream
        -bitacora_ : fstream
        +iniciar(simulador) void
        +guardarEstado(simulador) void
        +finalizar(simulador, motivo) void
    }
    class Ejecucion {
        -simulador_ : Simulador
        -exportacion_ : Exportacion
        +iniciar(configuracion) void
        +avanzar() bool
        +finalizar(motivo) void
    }
    class Ventana {
        -ventana_ : sf::RenderWindow
        -camara_ : Camara
        -estelas_ : Estela[9]
        +procesarEventos() Entrada
        +dibujar(simulador, pausado, velocidad, actualizarResumen) void
    }
    ConfiguracionSistema *-- PlanetaInicial
    Simulador *-- CuerpoCeleste : estrella y arreglo dinamico
    CuerpoCeleste *-- Vector2D : posicion velocidad aceleracion
    Ejecucion *-- Simulador
    Ejecucion *-- Exportacion
    Simulador ..> ConfiguracionSistema : inicializa
    Exportacion ..> Simulador : consulta
    Ventana ..> Simulador : dibuja sin cambiar la fisica
```

`main.cpp` llama a `Visualizacion::ejecutar` o ejecuta el modo numérico. `Visualizacion::ejecutar` conserva una sola `Ventana` y una `Ejecucion`. Las teclas se reciben desde eventos SFML. `Ejecucion` coordina las muestras CSV y el registro de incidentes; `Simulador` realiza la física. El arreglo dinámico se reserva con `new[]` en el constructor de `Simulador` y se libera con `delete[]` en su destructor. Se evita la copia del objeto para no duplicar el puntero.
