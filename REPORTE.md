# Reporte de la refactorización final

## Versión conservada

Antes de editar se revisaron las fuentes y `git status`. La versión funcional previa quedó en la rama Git `codex/version-funcional-previa`, confirmación `9c8af02`. La refactorización está en `codex/refactorizacion-final`. Las carpetas y ZIP no rastreados que ya existían se dejaron intactos.

## Simplificaciones

| Antes | Ahora |
|---|---|
| Entrada y captura de teclas de terminal con código específico de Windows/POSIX | Menú de tres opciones con `getline`; teclas de simulación capturadas por SFML en la propia ventana |
| `mt19937`, distribuciones, `shuffle`, `optional`, `string_view`, `from_chars` y callback `std::function` | `srand(semilla)`, `rand()`, funciones convencionales, estructuras y arreglos |
| Motor, exportación y entrada dentro de `main.cpp` | `main.cpp` para entrada; `fisica.cpp` para física y exportación; `visualizacion.cpp` para gráficos |
| Diez planetas manuales y valores amplios | De 2 a 5 planetas; rangos físicos pedidos para el ejercicio |
| Multiplicador 1000× | Solo 0,1× a 10× |

El arreglo de planetas usa memoria dinámica con `new[]` y `delete[]`. No se usa `std::vector`. Las ecuaciones de aceleración y Velocity Verlet aparecen como operaciones algebraicas por componentes. Se mantiene la detección de cruces de umbral dentro de cada paso para evitar evaluar una singularidad gravitatoria. La visualización existente se conservó salvo la conexión directa de los controles SFML y la reducción del arreglo al máximo solar de nueve cuerpos.

## Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| Compilación gráfica y numérica en Windows, CMake + GCC UCRT64 | Correctas, sin errores de compilación |
| Sistema ligero: 0,1 / 1 / 0,3 UMT a 0,7 / 1,5 / 3 UA; semilla 42 | 4 000 pasos de 3 600 s sin incidente |
| Sistema masivo: tres cuerpos de 150 UMT a 0,5 / 0,53 / 0,56 UA; semilla 42 | Encuentro cercano entre ID 1 y 2; último estado válido en el paso 78 |
| Misma semilla, masas y radios | `planetas.txt` idéntico byte a byte en dos ejecuciones de 243 pasos |
| Entradas inválidas | Menú, masa estelar, cantidad, masas/radios y argumentos inválidos rechazados y, cuando corresponde, solicitados de nuevo |
| Ventana SFML | Abre; Espacio pausa/reanuda; R crea una nueva ejecución con reinicio; N vuelve al menú; Esc cierra y registra el motivo |
| Exportación | Cabecera CSV, finitud, rapidez, orden `(tiempo, ID)`, muestra inicial, cada 120 pasos y final, motivos en `ejecucion.txt` |
| Física | Aceleraciones contrastadas con cálculo independiente; tangencia y rango de `e` inicial; posición y velocidad del primer paso verificadas con las ecuaciones de Verlet |
| Perfil solar | Nueve cuerpos exportados; configuración identificada como Sistema Solar |
| Memoria dinámica | `pruebas/memoria.cpp` compilada con MSVC Debug CRT: 2 a 5 planetas y perfil solar, sin bloques residuales |

La comparación independiente de paso temporal parte del **mismo CSV inicial** para dos planetas ligeros durante 100 días. El ejecutable final conserva 3 600 s. El script de prueba reproduce exactamente su resultado con ese paso y calcula además 1 800 s y 900 s:

| Comparación | Máxima diferencia de posición |
|---|---:|
| 3 600 s frente a 1 800 s | 136 103 m |
| 3 600 s frente a 900 s | 170 129 m |
| 1 800 s frente a 900 s | 34 026 m |

El resultado de 1 800 s está más cerca del cálculo de referencia de 900 s para este caso. La comparación no demuestra exactitud absoluta frente a una efeméride real. Los scripts son `pruebas/validar.py`, `pruebas/comparar_pasos.py` y `pruebas/ventana.py`.

## Límites físicos y numéricos

**Inestabilidad física:** un sistema con planetas masivos y próximos puede intercambiar energía orbital mediante perturbaciones mutuas y producir encuentros o expulsiones aun con integración exacta. No se fuerza una órbita estable ni circular.

**Error numérico:** un paso fijo de 3 600 s aproxima una trayectoria continua. Cerca de un encuentro, la aceleración cambia rápidamente y ese paso puede ser insuficiente. Velocity Verlet es de segundo orden, pero el umbral de encuentro conserva el último estado válido antes de una zona de fuerza muy grande. La comparación de pasos cuantifica sensibilidad en un escenario, no cubre todos los sistemas.

**Límites artificiales:** 0,06 UA con el Sol y 0,03 UA entre planetas son barreras de seguridad numérica, no radios físicos. El dominio de 15 UA manual y 60 UA solar elimina cuerpos del cálculo; una salida del dominio no equivale necesariamente a una órbita físicamente no ligada. El modelo también fija la estrella, proyecta el movimiento a 2D y omite otras fuerzas.

## Cantidad de líneas

Líneas físicas, incluidos comentarios y líneas en blanco, medidas al terminar la refactorización:

| Archivo | Líneas |
|---|---:|
| `main.cpp` | 167 |
| `fisica.cpp` | 429 |
| `simulador.hpp` | 151 |
| `visualizacion.cpp` | 382 |
| `visualizacion.hpp` | 14 |
| `CMakeLists.txt` | 37 |
| **Total de estos archivos** | **1 180** |

La cantidad de líneas no se usó como criterio de corrección. `visualizacion.cpp` concentra más líneas porque SFML necesita gestionar cámara, eventos, texto, estelas y dibujo.

## Asistencia de IA

La **sección gráfica fue desarrollada mediante IA**. También se usó asistencia de IA para refactorizar el motor, el menú, la exportación, las pruebas y la documentación. Los requisitos y prioridades físicas fueron especificados por el usuario; se verificaron los comportamientos descritos mediante compilación y ejecución. La atribución no sustituye la revisión y comprensión del equipo que presentará el proyecto.
