# Reporte de simplificación académica definitiva

## Respaldo y alcance

Antes de editar se revisó Git: la versión funcional está en el commit `76ce579` de `codex/consolidacion-final`. El trabajo actual se hizo en `codex/simplificacion-academica-definitiva`; las carpetas y ZIP no rastreados del usuario no se tocaron. Solo `main.cpp` y `simulador.hpp` contienen código académico. `visualizacion.cpp/.hpp` siguen separados y el dibujo se adaptó solo a los nuevos getters y a los retornos de las funciones de ejecución.

## Cambios concretos

| Tipo | Antes | Ahora |
|---|---|---|
| Bibliotecas académicas eliminadas | `<filesystem>`, `<stdexcept>`, `<limits>` | No se incluyen |
| Biblioteca adicional conservada | `<sstream>` | `istringstream` verifica la línea completa, en especial `masa distancia`, y rechaza texto sobrante |
| Entrada principal | `argc`, `argv`, `Opciones`, `leerNatural`, `leerOpciones`, menú con tres entradas | `int main()` y menú 1/2/3/0; `leerEntero` y `leerNumero` con bucles y fin de entrada controlado |
| Errores académicos | `throw`, `try/catch` y excepciones de archivos | Condicionales y retornos `bool`; se comprueba apertura, escritura y `flush` |
| Archivos | Carpetas creadas con `filesystem`, `fstream`, precisión de 16 cifras | Pares planos numerados con `ofstream`, `setprecision(10)` y apertura en modo añadir |
| Estado de cuerpos | `CuerpoCeleste` como `struct` con campos públicos | Clase con campos privados, constructores y getters; métodos de actualización necesarios |
| Colecciones auxiliares | Arreglo de punteros por ID al exportar | Bucles sencillos para cada ID, sin arreglo auxiliar |
| Fórmulas | `hypot` | `sqrt(x*x+y*y)` explícito |
| Constantes y comprobaciones | `inline constexpr`, `static_assert` | `const`; se quitó la aserción redundante de la tabla Solar |
| Clases conservadas | `Simulador`; `CuerpoCeleste` era estructura | `Simulador` y `CuerpoCeleste`, con encapsulamiento y composición, sin herencia |

El motor conserva `new[]`, `delete[]`, prohibición de copia de `Simulador`, `double`, `rand()/srand()`, `isfinite`, gravitación 2D planeta–Sol y planeta–planeta, estrella fija, Velocity Verlet de 3600 s, encuentros y retiro del dominio. No se usó `std::vector`, lambda ni plantillas propias. La opción 3 permite semilla y cantidad de pasos sin gráficos. La física no se ajustó para mejorar la apariencia visual.

## Líneas físicas

Contadas con líneas en blanco y comentarios, comparando con `76ce579`:

| Archivo | Antes | Después | Cambio |
|---|---:|---:|---:|
| `main.cpp` | 518 | 485 | −33 |
| `simulador.hpp` | 110 | 120 | +10 |
| **Académico total** | **628** | **605** | **−23** |
| `visualizacion.cpp` | 382 | 383 | +1 |
| `visualizacion.hpp` | 14 | 14 | 0 |

La reducción de líneas es modesta. La simplificación principal es de conceptos y rutas de control: desaparecen el analizador de argumentos, la gestión de directorios y las excepciones explícitas. La meta orientativa de 300–380 líneas en `main.cpp` no se alcanzó; quitar fórmulas, validaciones o registros necesarios para cumplirla habría perjudicado la corrección y la legibilidad. `simulador.hpp` quedó en 120 líneas, dentro del intervalo orientativo.

## Validación ejecutada

| Prueba | Resultado |
|---|---|
| Compilación GCC UCRT64 con CMake, numérica y SFML 3.1.0 | Ambas correctas |
| Sistema ligero, semilla 42 | 4000 pasos sin incidente |
| Tres planetas de 150 UMT cercanos | Encuentro cercano registrado |
| CSV y bitácora | Cabecera, orden tiempo/ID, muestra cada 120 pasos, final, archivos numerados y preservación del par previo |
| Apertura fallida | Si los nombres esperados son directorios, se informa el error y el programa termina con código 1 |
| Gravedad, tangencia, rapidez inicial y primera actualización Verlet | Correctas con tolerancia acorde a 10 decimales exportados |
| Semilla repetida | CSV idénticos entre ejecuciones del mismo ejecutable |
| Entradas inválidas y fin de entrada | Rechazo de semilla negativa/fuera de rango, pasos y masas/distancias inválidas; sin bucles infinitos |
| Perfil Solar | Nueve cuerpos iniciales y bitácora correcta |
| Ventana | Abre; pausa, R, N, S, Esc y velocidades 1×/100× verificadas |
| Memoria dinámica | 100 ciclos con 2–5 planetas y perfil Solar; reservas y liberaciones de arreglos equilibradas |
| Versión anterior frente a actual | Casos ligero, masivo y Solar: 12, 6 y 27 filas; desvío relativo máximo `4,23×10⁻¹¹` |
| Paso temporal independiente a 100 días | 3600/1800 s difieren 136 103 m; frente a referencia de 900 s, errores de 170 129 m y 34 026 m |

Las pruebas están en `pruebas/validar.py`, `comparar_versiones.py`, `comparar_pasos.py`, `ventana.py` y `memoria.cpp`. La comparación temporal no altera el paso de 3600 s del ejecutable. El contador de memoria comprueba específicamente el equilibrio de `new[]`/`delete[]`; no sustituye un detector general de fugas. La exactitud astronómica de los datos del perfil Solar tampoco se volvió a validar contra JPL.

## Interpretación física y límites

Los planetas masivos y próximos se perturban más y pueden llegar a un encuentro físicamente inestable. El paso fijo de 3600 s introduce un error numérico que aumenta cuando la aceleración cambia rápido; la comparación con 1800 s permite estimar su efecto. Los umbrales de 0,06 y 0,03 UA y las fronteras de 15/60 UA son decisiones artificiales de seguridad y presentación. El encuentro se estima mediante el segmento relativo de un paso, no mediante la trayectoria continua exacta. La estrella no se mueve, el sistema es plano y no se consideran fuerzas no gravitatorias.

## Asistencia de IA

La visualización SFML fue desarrollada con asistencia de IA. También hubo asistencia de IA en la simplificación del código académico, la adaptación de pruebas, la comparación numérica y esta documentación. Los requisitos y parámetros físicos fueron proporcionados por el proyecto; el equipo debe comprender y poder defender las ecuaciones y las decisiones de implementación.
