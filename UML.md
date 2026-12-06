# UML de la versión final

En los diagramas `+` indica acceso público y `-` acceso privado. Los arreglos muestran su capacidad reservada; en el sistema manual solo se activan entre dos y cinco planetas. Las funciones libres, como `modulo`, `distanciaMinima`, `leerMenu` y `Visualizacion::ejecutar`, no aparecen como métodos porque no pertenecen a una clase.

## Modelo físico y exportación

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
    class Categoria {
        <<enumeration>>
        Estrella
        Planeta
    }
    class Encuentro {
        <<struct>>
        +int id1
        +int id2
        +double distancia
        +detectado() bool
    }
    class CuerpoCeleste {
        -int id_
        -const char* nombre_
        -Categoria categoria_
        -double masa_
        -Vector2D posicion_
        -Vector2D velocidad_
        -Vector2D aceleracion_
        -bool activo_
        +CuerpoCeleste()
        +CuerpoCeleste(id, categoria, masa, posicion, velocidad, nombre)
        +id() int
        +nombre() const char*
        +categoria() Categoria
        +masa() double
        +posicion() Vector2D
        +velocidad() Vector2D
        +aceleracion() Vector2D
        +activo() bool
        +actualizarPosicion(posicion) void
        +actualizarVelocidad(velocidad) void
        +actualizarAceleracion(aceleracion) void
        +desactivar() void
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
        +Simulador(copia) deleted
        +operator=(copia) deleted
        +reiniciar(configuracion) void
        +avanzar() bool
        +estrella() const CuerpoCeleste&
        +planeta(indice) const CuerpoCeleste&
        +salida(indice) const CuerpoCeleste&
        +cantidad() int
        +cantidadSalidas() int
        +semilla() unsigned
        +sistemaSolar() bool
        +nombreCuerpo(id) const char*
        +pasos() long long
        +tiempo() double
        +encuentro() const Encuentro&
        +detenido() bool
        -calcularAceleraciones(posiciones, aceleraciones) void
        -actualizarAceleraciones() void
        -detectarEncuentro(posiciones) Encuentro
        -retirarFueraDelDominio() void
    }
    class Exportacion {
        -std::filesystem::path carpeta_
        -std::fstream datos_
        -std::fstream bitacora_
        -long long ultimoPaso_
        +iniciar(simulador) void
        +guardarEstado(simulador) void
        +registrarSalida(cuerpo, paso) void
        +registrarEncuentro(simulador) void
        +finalizar(simulador, motivo) void
        -guardarCuerpo(cuerpo, paso) void
    }
    class Ejecucion {
        -Simulador simulador_
        -Exportacion exportacion_
        +iniciar(configuracion) void
        +avanzar() bool
        +finalizar(motivo) void
        +simulador() const Simulador&
    }
    ConfiguracionSistema "1" *-- "9" PlanetaInicial : arreglo
    CuerpoCeleste "1" *-- "3" Vector2D : estado
    CuerpoCeleste --> Categoria : clasificacion
    Simulador "1" *-- "1" CuerpoCeleste : estrella
    Simulador "1" *-- "9" CuerpoCeleste : planetas dinamicos
    Simulador "1" *-- "9" CuerpoCeleste : copias de salidas
    Simulador "1" *-- "1" Encuentro : ultimo encuentro
    Simulador ..> ConfiguracionSistema : reiniciar
    Exportacion ..> Simulador : lee estado
    Ejecucion "1" *-- "1" Simulador
    Ejecucion "1" *-- "1" Exportacion
```

`Simulador` reserva nueve objetos `CuerpoCeleste` con `new[]` y los libera con `delete[]`. Su constructor de copia y operador de asignación están **eliminados** para impedir copias accidentales del puntero. Las masas y distancias de `ConfiguracionSistema` se almacenan en SI. `Exportacion` abre una carpeta nueva por ejecución, y `Ejecucion` decide cuándo escribir cada muestra y cada incidente.

Las firmas con parámetros del modelo son:

| Clase | Método | Tipos de parámetros |
|---|---|---|
| `CuerpoCeleste` | Constructor completo | `int, Categoria, double, Vector2D, Vector2D, const char*` |
| `CuerpoCeleste` | `actualizarPosicion`, `actualizarVelocidad`, `actualizarAceleracion` | `Vector2D` cada uno |
| `Simulador` | `reiniciar` | `const ConfiguracionSistema&` |
| `Simulador` | `planeta`, `salida`, `nombreCuerpo` | `int` cada uno |
| `Simulador` | `calcularAceleraciones` | `const Vector2D[]`, `Vector2D[]` |
| `Simulador` | `detectarEncuentro` | `const Vector2D[]` |
| `Exportacion` | `iniciar`, `guardarEstado`, `registrarEncuentro` | `const Simulador&` cada uno |
| `Exportacion` | `registrarSalida` | `const CuerpoCeleste&`, `long long` |
| `Exportacion` | `finalizar` | `const Simulador&`, `const char*` |
| `Exportacion` | `guardarCuerpo` | `const CuerpoCeleste&`, `long long` |
| `Ejecucion` | `iniciar`, `finalizar` | `const ConfiguracionSistema&`; `const char*`, respectivamente |

Los métodos de consulta que devuelven el estado sin modificarlo se declaran `const` en el código.

Dos estructuras auxiliares también forman parte de la implementación:

```mermaid
classDiagram
    class Opciones {
        <<struct>>
        +unsigned semilla
        +unsigned pasos
        +bool sinGraficos
        +bool ayuda
    }
    class CuerpoSolar {
        <<struct>>
        +const char* nombre
        +double masaUMT
        +Vector2D posicionKm
        +Vector2D velocidadKmS
    }
    class Vector2D
    CuerpoSolar "1" *-- "2" Vector2D : posicion y velocidad
```

`Opciones` se usa solo al leer argumentos en `main.cpp`. `CuerpoSolar` describe las nueve filas constantes del perfil solar dentro de `fisica.cpp`.

## Ventana SFML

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

`Camara`, `Estela` y `Ventana` están definidos dentro de `visualizacion.cpp` y no modifican las ecuaciones físicas. `Visualizacion::ejecutar` es una función libre que contiene una `Ventana` y una `Ejecucion`; recibe las teclas de la ventana, coordina las pausas y ejecuta pasos de `Simulador` mediante `Ejecucion`.

| Clase | Método | Tipos de parámetros |
|---|---|---|
| `Camara` | Constructor, `aPixeles`, `desplazar`, `zoom` | `bool`; `Vector2D`; `sf::Vector2i`; `float`, respectivamente |
| `Estela` | `agregar`, `dibujar` | `Vector2D`; `sf::RenderWindow&`, `const Camara&`, `sf::Color` |
| `Ventana` | Constructor, `procesarRaton` | `bool`; `const sf::Event&` |
| `Ventana` | `reiniciar`, `muestrear` | `const Simulador&` cada uno |
| `Ventana` | `dibujar` | `const Simulador&`, `bool`, `double`, `bool` |
