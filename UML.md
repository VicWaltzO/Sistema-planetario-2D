# UML de la versión académica

`main.cpp` y `simulador.hpp` contienen las clases y estructuras académicas. `+` indica miembros públicos y `-` privados. Los arreglos muestran su capacidad máxima.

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
        -int id_
        -string nombre_
        -double masa_
        -Vector2D posicion_
        -Vector2D velocidad_
        -Vector2D aceleracion_
        -bool activo_
        +CuerpoCeleste()
        +CuerpoCeleste(id, masa, posicion, velocidad, nombre)
        +id() int
        +nombre() string
        +masa() double
        +posicion() Vector2D
        +velocidad() Vector2D
        +aceleracion() Vector2D
        +activo() bool
        +actualizarAceleracion(a) void
        +actualizarMovimiento(p, v, a) void
        +desactivar() void
    }
    class Encuentro {
        <<struct>>
        +int id1
        +int id2
        +double distancia
        +detectado() bool
    }
    class Simulador {
        -CuerpoCeleste* planetas_
        -CuerpoCeleste estrella_
        -CuerpoCeleste salidas_[9]
        -int cantidad_
        -int cantidadSalidas_
        -unsigned semilla_
        -bool sistemaSolar_
        -long long pasos_
        -Encuentro encuentro_
        -bool errorNumerico_
        +Simulador()
        +~Simulador()
        +reiniciar(configuracion) bool
        +avanzar() bool
        +estrella() CuerpoCeleste
        +planeta(i) CuerpoCeleste
        +salida(i) CuerpoCeleste
        +cantidad() int
        +cantidadSalidas() int
        +semilla() unsigned
        +sistemaSolar() bool
        +pasos() long long
        +tiempo() double
        +encuentro() Encuentro
        +detenido() bool
        +errorNumerico() bool
        +nombreCuerpo(id) string
        -calcularAceleraciones(posiciones, aceleraciones) void
        -actualizarAceleraciones() void
        -detectarEncuentro(posiciones) Encuentro
        -retirarFueraDelDominio() void
    }
    class Ejecucion {
        <<struct>>
        +Simulador simulador
        +ofstream datos
        +ofstream bitacora
        +long long ultimoPaso
        +bool errorArchivo
    }
    class CuerpoSolar {
        <<struct>>
        +string nombre
        +double masaUMT
        +Vector2D posicionKm
        +Vector2D velocidadKmS
    }
    ConfiguracionSistema "1" *-- "9" PlanetaInicial
    CuerpoCeleste "1" *-- "3" Vector2D
    Simulador "1" *-- "1" CuerpoCeleste : estrella
    Simulador "1" *-- "9" CuerpoCeleste : planetas mediante new[]
    Simulador "1" *-- "9" CuerpoCeleste : salidas
    Simulador "1" *-- "1" Encuentro
    Ejecucion "1" *-- "1" Simulador
    Simulador ..> ConfiguracionSistema : reiniciar
    Simulador ..> CuerpoSolar : perfil Solar
```

`Simulador` reserva `planetas_` con `new[]` y lo libera con `delete[]`. Sus operaciones de copia están deshabilitadas para impedir duplicar el puntero propietario. `errorNumerico_` detiene el avance si una posición, aceleración o velocidad deja de ser finita. Las funciones convencionales `iniciarEjecucion`, `avanzarEjecucion` y `finalizarEjecucion` administran los archivos y llaman al simulador. `guardarEstado` escribe una muestra CSV. `finalizarEjecucion` decide un único motivo final a partir del estado del simulador y de los archivos.

## Visualización

`visualizacion.cpp` conserva `Camara`, `Estela` y `Ventana`. La función `Visualizacion::ejecutar` posee una ventana y una `Ejecucion`; lee el estado mediante los getters de `CuerpoCeleste` y `Simulador`. La ventana maneja eventos SFML, zoom, desplazamiento, estelas, pausa y velocidades 1×/100×. No calcula fuerzas ni integra las órbitas.
