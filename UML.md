# Diagrama de clases del simulador

Los diagramas muestran los miembros usados en la sustentación. El signo `+` indica acceso público y el signo `-` indica acceso privado. El rombo negro indica composición y la flecha discontinua indica dependencia.

## Ejecución y exportación

```mermaid
classDiagram
    direction LR
    class ConfiguracionSistema {
        <<struct>>
    }
    class Ejecucion {
        -simulador_ Simulador
        -exportacion_ Exportacion
        +iniciar(configuracion) void
        +avanzar() bool
        +finalizar(motivo) void
    }
    class Simulador {
        -estrella_ CuerpoCeleste
        -planetas_ CuerpoCeleste* const
        -cantidad_ int
        +reiniciar(configuracion) void
        +avanzar() bool
        -calcularAceleraciones(posiciones, aceleraciones) void
    }
    class Exportacion {
        -datos_ ofstream
        -bitacora_ ofstream
        -ultimoPaso_ long long
        +iniciar(simulador) void
        +guardarEstado(const Simulador& simulador) void
        +finalizar(simulador, motivo) void
        -guardarCuerpo(cuerpo, paso) void
    }
    Ejecucion "1" *-- "1" Simulador : coordina
    Ejecucion "1" *-- "1" Exportacion : coordina
    Ejecucion ..> ConfiguracionSistema : recibe parámetros
    Simulador ..> ConfiguracionSistema : inicializa
    Exportacion ..> Simulador : consulta
```

`main.cpp` lee los parámetros, muestra el menú en la terminal, coordina las ejecuciones y contiene la física y la exportación. `ConfiguracionSistema` reúne la semilla, la masa estelar, la cantidad de planetas y las masas y distancias de entrada en unidades del Sistema Internacional.

## Modelo de cuerpos celestes

```mermaid
classDiagram
    direction LR
    class Simulador {
        -estrella_ CuerpoCeleste
        -planetas_ CuerpoCeleste* const
        -cantidad_ int
        +Simulador()
        +planeta(int indice) const CuerpoCeleste&
        -detectarEncuentro(posiciones) Encuentro
    }
    class CuerpoCeleste {
        -id_ int
        -masa_ double
        -posicion_ Vector2D
        -velocidad_ Vector2D
        -aceleracion_ Vector2D
        -activo_ bool
        +CuerpoCeleste(id, categoria, masa, posicion, velocidad)
        +id() int
        +posicion() Vector2D
        +actualizarPosicion(posicion) void
    }
    class Vector2D {
        <<struct>>
        +x double
        +y double
    }
    Simulador "1" *-- "1" CuerpoCeleste : estrella
    Simulador "1" *-- "10" CuerpoCeleste : almacenamiento de planetas
    CuerpoCeleste "1" *-- "3" Vector2D : estado
```

El arreglo tiene diez espacios reservados. La configuración manual admite de cero a diez planetas; el perfil del Sistema Solar carga los ocho planetas y Plutón. La cantidad activa puede disminuir durante la ejecución. El simulador conserva las copias de las salidas del último paso para que el exportador pueda registrarlas. La estrella y los planetas comparten la clase `CuerpoCeleste` y se distinguen por su categoría.

## Ventana y controles

```mermaid
classDiagram
    direction LR
    class Ventana {
        -ventana_ sf::RenderWindow
        -camara_ Camara
        -arrastrando_ bool
        +Ventana()
        +procesarEventos() bool
        +muestrear(simulador) void
        +dibujar(simulador, pausado, velocidad, actualizarResumen) void
        -procesarRaton(evento) void
    }
    class Camara {
        -origen_ sf::Vector2f
        -escala_ float
        +aPixeles(posicion) sf::Vector2f
        +desplazar(diferencia) void
        +zoom(factor) void
    }
    class Estela {
        -siguiente_ int
        -cantidad_ int
        -linea_ sf::VertexArray
        +Estela()
        +reiniciar() void
        +agregar(posicion) void
        +dibujar(ventana, camara, color) void
    }
    class Simulador
    Ventana "1" *-- "1" Camara : contiene
    Ventana "1" *-- "10" Estela : contiene
    Ventana ..> Simulador : consulta por referencia const
    Estela ..> Camara : proyecta puntos
```

`Visualizacion::ejecutar(configuracion, leerTerminal)` gestiona la ventana SFML y consulta la función `leerTerminal` para obtener las acciones del menú. Allí, **R** reinicia la ejecución con la misma configuración y limpia las estelas. **N** finaliza la ejecución, cierra la ventana y devuelve `true` para que `main` pida otro sistema. `Ventana::procesarEventos` gestiona la cámara y devuelve `false` cuando se pulsa el botón de cierre.
