# Reporte de revisión final

## Respaldo y alcance

Se revisó `git status` antes de editar. La última versión funcional estaba en `253a349`; la modificación pendiente de `fisica.cpp` se examinó y se conservó en la rama `codex/pre-revision-final`, confirmación `95e4e93`. Los archivos fuente de esta revisión están en `codex/revision-final`. Los ZIP, carpetas y diagramas no rastreados que ya existían se dejaron intactos.

Se mantuvieron la estrella fija, la gravedad entre planetas y con el Sol, las condiciones iniciales, Velocity Verlet de 3 600 s, la ventana SFML y el CSV. Los intervalos manuales siguen siendo 0,5–3 UMS, 2–5 planetas, 0–150 UMT y 0,2–5 UA.

## Organización y simplificaciones

| Componente | Responsabilidad final |
|---|---|
| `main.cpp` | Menú, lectura, validación y arranque del modo gráfico o numérico |
| `simulador.hpp` y `fisica.cpp` | Constantes SI, cuerpos, condiciones iniciales, gravedad, integración, encuentros y dominio |
| `exportacion.hpp` y `exportacion.cpp` | Carpetas nuevas, CSV, bitácora y coordinación de las muestras |
| `visualizacion.hpp` y `visualizacion.cpp` | Ventana SFML, cámara, estelas, controles y ritmo de ejecución |

Se eliminó del motor la creación de carpetas y la escritura de archivos. El constructor, destructor y métodos de `CuerpoCeleste` y `Simulador` se agruparon con el modelo físico. Se quitaron los separadores decorativos. Se sustituyeron `cruceUmbral` y `considerarEncuentro`, que calculaban una fracción de cruce, por `distanciaMinima`: se proyecta el origen sobre el segmento de separación relativa y se comprueba el umbral. La prueba sigue detectando un acercamiento que ocurra entre los extremos del paso, sin afirmar un instante exacto. Se conservaron `abrirArchivo` y `guardarCuerpo` porque resuelven, respectivamente, la apertura uniforme de dos archivos y la escritura de cada fila CSV. `Ejecucion` continúa coordinando física y muestras para evitar duplicar esa lógica en terminal y ventana.

Las velocidades de 0,1×, 2×, 5× y 10× se retiraron. Solo quedan **1×** y **100×**, seleccionables con 1 y 2. Ambos factores alteran la cantidad de pasos por segundo real; `PASO` sigue fijo en 3 600 s. S y Esc cierran correctamente. El renderizado de cuerpos, estelas, cámara y texto no se reescribió.

## Tabla de líneas

Líneas físicas, incluidos comentarios y líneas en blanco. «Antes» corresponde al respaldo `95e4e93`.

| Archivo | Antes | Ahora |
|---|---:|---:|
| `main.cpp` | 167 | 167 |
| `simulador.hpp` | 151 | 117 |
| `fisica.cpp` | 424 | 264 |
| `exportacion.hpp` | 0 | 36 |
| `exportacion.cpp` | 0 | 151 |
| `visualizacion.hpp` | 14 | 14 |
| `visualizacion.cpp` | 382 | 383 |
| `CMakeLists.txt` | 37 | 37 |
| **Total** | **1 175** | **1 169** |

La reducción de líneas es pequeña porque el objetivo fue hacer visibles las responsabilidades y conservar las ecuaciones. No se quitaron comprobaciones para alcanzar una cifra.

## Pruebas ejecutadas

| Comprobación | Resultado |
|---|---|
| Compilación completa con CMake, GCC UCRT64, SFML 3.1.0 y variante numérica | Ambas correctas |
| Apertura real de ventana SFML; teclas 1, 2, Espacio, R, N, S y Esc | Correctas; en una medición de 0,5 s hubo 114 pasos a 1× y 11 541 a 100×, sin cambiar el paso físico |
| Reinicio con la misma semilla | Las filas iniciales de los nueve cuerpos solares fueron idénticas en ambas ejecuciones |
| Menú manual, perfil solar y entradas inválidas | Comprobados; los valores fuera de rango se rechazaron |
| Sistema ligero: 0,1/1/0,3 UMT a 0,7/1,5/3 UA; semilla 42 | 4 000 pasos sin incidente |
| Sistema masivo: tres cuerpos de 150 UMT a 0,5/0,53/0,56 UA; semilla 42 | Encuentro cercano entre ID 1 y 2, último estado válido en el paso 78 |
| CSV y bitácora | Orden por tiempo e ID, rapidez coherente, muestra inicial, periódica y final, archivos no sobrescritos |
| Gravedad y Velocity Verlet | Aceleraciones contrastadas independientemente; posiciones y velocidades del primer paso verificadas |
| Cruce geométrico y memoria con MSVC Debug CRT | Se detectó un cruce entre extremos separados; arreglo de 2 a 5 planetas y perfil solar sin bloques residuales |

Una prueba independiente partió del mismo CSV inicial y calculó un escenario ligero durante 100 días con pasos de 3 600, 1 800 y 900 s. El cálculo independiente de 3 600 s coincidió con el ejecutable. La diferencia máxima entre 3 600 y 1 800 s fue **136 103 m**; frente a 900 s, las diferencias fueron **170 129 m** y **34 026 m**, respectivamente. El ejecutable final no usa 1 800 ni 900 s.

Los comandos reproducibles están en `README.md`; los scripts son `pruebas/validar.py`, `pruebas/comparar_pasos.py`, `pruebas/ventana.py` y `pruebas/memoria.cpp`.

## Limitaciones

Un sistema de cuerpos masivos cercanos puede sufrir encuentros por su propia dinámica física. El error numérico aumenta cerca de interacciones fuertes porque el paso es fijo. Los umbrales de 0,06 UA con la estrella y 0,03 UA entre planetas, además del dominio de 15 UA manual y 60 UA solar, son decisiones numéricas artificiales, no radios físicos. La distancia mínima se estima sobre un segmento lineal del paso, no sobre la trayectoria continua exacta. El modelo es plano, fija la estrella y omite fuerzas distintas de la gravedad newtoniana. La exactitud astronómica de los datos del perfil solar no se volvió a contrastar en esta revisión.

## Asistencia de IA

La sección gráfica se desarrolló con asistencia de inteligencia artificial y está identificada en `visualizacion.cpp` y `README.md`. También hubo asistencia de IA en la revisión, reorganización y pruebas del modelo físico y la exportación, así como en esta documentación. El equipo debe comprender y poder explicar el código y los resultados durante la sustentación.
