# Reporte de la simplificación final

## Punto de partida

Se trabajó sobre `codex/simplificacion-localizada-final` desde el commit funcional `7bd6baa`, que conserva la versión anterior. Antes de editar, `main.cpp` tenía 497 líneas y `simulador.hpp`, 122. Los archivos gráficos seguían separados; `visualizacion.cpp` usaba `Ejecucion`, el estado del simulador y las funciones de inicio, avance y cierre.

## Cambios realizados

| Área | Simplificación |
|---|---|
| Entrada | Se eliminó `<sstream>`. `cin` lee cada dato; masa y distancia se piden por separado y una línea inválida se descarta. |
| CSV | `guardarEstado()` recorre una vez los cuerpos activos y los retirados. El archivo queda ordenado por tiempo; no se ordena cada muestra por ID. |
| Ejecución | Se retiró el booleano `errorArchivo`; el estado de los dos `ofstream` indica si pueden seguir escribiendo. |
| Física | Se retiró el estado `errorNumerico_` y la comprobación triple por paso. Los rangos de entrada y los umbrales de encuentro permanecen. Las ecuaciones no cambiaron. |
| Clases | Se colocaron los atributos privados antes de los métodos públicos en `CuerpoCeleste` y `Simulador`. |
| Funciones completas eliminadas | Ninguna: las funciones de inicio, muestreo, avance y cierre tienen tareas distintas. |
| Bibliotecas eliminadas | Solo `<sstream>` en esta revisión; no se incorporó ninguna. |

`main.cpp` usa `iostream`, `fstream`, `cmath`, `string`, `cstdlib`, `ctime` e `iomanip`. `simulador.hpp` usa `fstream` y `string`. No se incorporaron `filesystem`, `limits`, `stdexcept`, excepciones explícitas, plantillas ni argumentos de consola.

## Líneas

Conteo físico, incluyendo comentarios y líneas vacías:

| Archivo | Antes | Ahora | Diferencia |
|---|---:|---:|---:|
| `main.cpp` | 497 | 458 | −39 |
| `simulador.hpp` | 122 | 119 | −3 |
| **Total académico** | **619** | **577** | **−42 (6,8 %)** |
| Bloque de exportación y ejecución | 112 | 92 | −20 |

La reducción es real, aunque queda por debajo del 18–32 % orientativo. El motor físico, las condiciones iniciales solares, el detector de encuentros y la salida de cuerpos ocupan la mayor parte de `main.cpp`; recortarlos cambiaría el modelo o trasladaría responsabilidades. La clase `Simulador`, sus getters, el destructor y la estructura `Ejecucion` mantienen `simulador.hpp` por encima de 110 líneas. No se comprimieron instrucciones para cumplir el objetivo.

## Comprobación

Se compilaron las variantes numérica y gráfica con GCC UCRT64 y SFML 3.1.0. Pasaron el menú y las entradas inválidas, la exportación CSV numerada, la preservación de resultados previos, la reproducibilidad con semilla 42, el encuentro cercano, el retiro de cuerpos, el cierre de archivos, la memoria dinámica y los controles gráficos 1×/100×. Los CSV de los escenarios ligero, masivo y Solar fueron idénticos a los del commit `7bd6baa` (12, 6 y 27 filas). La comparación separada de 3600 y 1800 s siguió dando una diferencia de 136 103 m a los 100 días.

## Límites

El programa no intenta resolver fallos numéricos extremos ajenos a los rangos de entrada. Los archivos numerados están pensados para ejecuciones secuenciales desde un mismo directorio. El modelo conserva el Sol fijo, dos dimensiones, paso temporal fijo, umbrales de encuentro y límites de dominio; no representa fuerzas no gravitatorias. La exactitud astronómica de la tabla inicial del Sistema Solar no se volvió a contrastar.

## Asistencia de IA

La visualización SFML fue desarrollada con asistencia de IA. Esta revisión también contó con asistencia de IA para simplificar la entrada, la exportación, la coordinación, las pruebas y la documentación. Los requisitos y parámetros físicos fueron proporcionados por el proyecto.
