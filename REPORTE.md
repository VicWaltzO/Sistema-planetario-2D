# Reporte de consolidación

## Punto de partida y respaldo

Se revisó Git antes de editar: la rama `codex/revision-final` estaba en `86da2e6` y no tenía cambios rastreados pendientes. La versión funcional completa sigue en ese commit. La consolidación se realizó en `codex/consolidacion-final`; los ZIP y carpetas no rastreados del usuario quedaron intactos.

## Líneas anteriores y posteriores

Líneas físicas, incluidos comentarios y espacios en blanco. «Antes» corresponde a `86da2e6`.

| Archivo | Antes | Después |
|---|---:|---:|
| `main.cpp` | 167 | 518 |
| `simulador.hpp` | 117 | 110 |
| `fisica.cpp` | 264 | 0 |
| `exportacion.hpp` | 36 | 0 |
| `exportacion.cpp` | 151 | 0 |
| `visualizacion.cpp` | 383 | 382 |
| `visualizacion.hpp` | 14 | 14 |
| `CMakeLists.txt` | 37 | 37 |
| **Total** | **1 169** | **1 061** |

Los tres archivos retirados tenían **451 líneas**; `main.cpp` aumentó **351** al absorber las operaciones necesarias. La reducción neta del proyecto es **108 líneas**. Contando solo el código académico de `main.cpp` y `simulador.hpp`, se pasó de **735** a **628 líneas**: una reducción real de **107**, además de la redistribución. El intervalo orientativo de 380–500 líneas no se alcanzó; conservé la validación de entradas, el control de singularidades, la bitácora y el CSV para mantener la corrección y la posibilidad de reproducir experimentos.

## Simplificaciones reales

- Se eliminaron la clase `Exportacion` y la clase coordinadora `Ejecucion`. Ahora `Ejecucion` es una estructura de cuatro datos, y funciones convencionales inician, avanzan, guardan y finalizan una corrida.
- `CuerpoCeleste` pasó a ser una estructura de estado con un constructor. Se eliminaron sus getters, setters, la categoría duplicada y el método `desactivar`; `Simulador` conserva el encapsulamiento del arreglo dinámico.
- Se eliminaron `abrirArchivo`, `guardarCuerpo`, `registrarSalida` y `registrarEncuentro` como funciones separadas. Sus operaciones breves quedaron junto al único flujo que las usa.
- Se mantuvieron `calcularAceleraciones`, `detectarEncuentro` y `actualizarAceleraciones` porque expresan pasos físicos diferentes y evitan repetir fórmulas.
- No se añadió código académico a `visualizacion.cpp`: solo se adaptaron las lecturas de los campos de `CuerpoCeleste` y las llamadas a las funciones de ejecución. El dibujo, la cámara, las estelas y los controles 1×/100× conservaron su comportamiento.

`CMakeLists.txt` compila `main.cpp` y, en la variante gráfica, `visualizacion.cpp`. Ningún archivo `.cpp` se incluye con `#include`. El motor mantiene `new[]`/`delete[]`, Velocity Verlet, paso fijo de 3 600 s y `double`; no utiliza `std::vector`.

## Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| Compilación numérica y gráfica con GCC UCRT64, CMake y SFML 3.1.0 | Correctas |
| Comparación con `86da2e6` de tres corridas con la misma semilla y entradas | CSV del sistema ligero, masivo y solar idénticos **byte a byte** |
| Sistema ligero, semilla 42 | 4 000 pasos sin incidente |
| Tres planetas de 150 UMT próximos, semilla 42 | Encuentro de ID 1 y 2; último estado válido en el paso 78 |
| Aceleraciones, primera actualización Verlet, tangencia, rapidez, orden CSV y entradas inválidas | Comprobados con `pruebas/validar.py` |
| Perfil solar, reinicio, nuevo sistema, pausa y cierre S/Esc | La ventana abrió y las teclas se verificaron con `pruebas/ventana.py` |
| Velocidades reales de ejecución | En 0,5 s se observaron 114 pasos a 1× y 11 331 a 100×; `PASO` siguió en 3 600 s |
| Memoria dinámica | MSVC Debug CRT, 2–5 planetas y perfil solar: sin bloques residuales |
| Prueba independiente de paso temporal | En 100 días, diferencia máxima de 136 103 m entre 3 600 y 1 800 s; el ejecutable coincidió con la réplica de 3 600 s |

Los tres CSV de referencia se guardaron temporalmente fuera del repositorio durante la comparación. `pruebas/comparar_pasos.py` ejecuta la comparación temporal sin cambiar el programa final.

## Límites físicos y pendientes

Los sistemas masivos y próximos pueden presentar inestabilidad física. El paso fijo puede acumular error, sobre todo cerca de encuentros. La distancia mínima se estima sobre el segmento del paso; no calcula la trayectoria continua exacta. Los umbrales de 0,06 UA y 0,03 UA, y los dominios de 15 UA y 60 UA, son límites numéricos artificiales. La estrella permanece fija, el movimiento se restringe a 2D y no se incluyen fuerzas no gravitatorias. La exactitud astronómica de la tabla del perfil solar no se volvió a contrastar.

## Asistencia de IA

El componente gráfico está identificado como desarrollado con asistencia de IA. También se utilizó asistencia de IA en esta consolidación, en las pruebas y en la documentación. El equipo debe comprender y poder explicar las ecuaciones y el flujo de datos durante la sustentación.
