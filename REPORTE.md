# Reporte de la simplificación localizada

## Versión preservada

Antes de modificar se comprobó Git. El código funcional anterior está en el commit `7d5f29c`, rama `codex/simplificacion-academica-definitiva`; esta revisión se hizo en `codex/simplificacion-localizada-final`. Los archivos no rastreados del usuario permanecieron intactos. `visualizacion.cpp` depende de `Ejecucion`, de `Simulador::detenido()` y de las funciones `iniciarEjecucion`, `avanzarEjecucion` y `finalizarEjecucion`; solo se ajustó para mostrar el error numérico y volver al menú ante errores de archivo.

## Cambios

| Elemento | Resultado |
|---|---|
| `guardarEstado()` | Conserva el recorrido por ID y una sola muestra por paso; ahora usa el estado `errorArchivo` sin un retorno `bool` duplicado |
| `iniciarEjecucion()` | La bitácora inicial contiene solo semilla, masa estelar, cantidad de cuerpos y paso temporal; conserva archivos numerados y verifica apertura y primera muestra |
| `avanzarEjecucion()` | Ya no devuelve un `bool` que los llamadores ignoraban; registra encuentros, salidas y errores numéricos |
| `finalizarEjecucion()` | Decide en un solo lugar el motivo final, cierra los dos `ofstream` y comprueba el resultado |
| `ejecutarSinGraficos()` | Dejó de devolver un resultado que el menú no necesita; ante fallo informa y vuelve al menú |
| `Simulador::avanzar()` | Verifica con `isfinite()` todas las posiciones, aceleraciones y velocidades nuevas antes de modificar los cuerpos |
| Funciones eliminadas | Ninguna función completa: las cuatro funciones de exportación tienen responsabilidades distintas |
| Bibliotecas eliminadas en esta revisión | Ninguna; `sstream` sigue siendo necesaria para validar `masa distancia` en una sola línea y rechazar texto adicional |

`Ejecucion` conserva sus cinco atributos: el simulador, dos archivos, el último paso exportado y el indicador de fallo de escritura. El último paso evita duplicar filas al cerrar; el indicador permite detener también la ventana. No se incorporaron `filesystem`, `limits`, `stdexcept`, excepciones explícitas, argumentos de consola ni código académico en SFML.

## Líneas

Se contaron líneas físicas, incluidos comentarios y espacios en blanco.

| Archivo | Antes (`7d5f29c`) | Después | Cambio |
|---|---:|---:|---:|
| `main.cpp` | 485 | 497 | +12 |
| `simulador.hpp` | 120 | 122 | +2 |
| **Académico total** | **605** | **619** | **+14** |
| Bloque de cuatro funciones de exportación en `main.cpp` | 112 | 112 | 0 |

No se alcanzó el objetivo orientativo de 505–560 líneas. La bitácora y la coordinación se hicieron más directas, pero la verificación del paso completo y la distinción de errores añaden código necesario. No se comprimieron instrucciones ni se trasladaron responsabilidades para reducir artificialmente el conteo.

## Funcionalidades conservadas y pruebas

Se conservaron `CuerpoCeleste`, `Simulador`, encapsulamiento, composición, `new[]`/`delete[]`, `= delete`, gravedad de Newton en 2D, Sol fijo, interacciones planeta–planeta, Velocity Verlet de 3600 s, condiciones iniciales y perfil Solar, detección de encuentros, salida del dominio, CSV ordenado y los controles 1×/100×.

| Prueba | Resultado |
|---|---|
| Compilación numérica y gráfica con GCC UCRT64/SFML 3.1.0 | Correcta |
| Menú, entradas inválidas y fin de entrada | Correctos; un fallo de apertura regresa al menú |
| CSV inicial, periódico y final; numeración y no sobrescritura | Correctos |
| Repetición con semilla 42 | CSV idénticos |
| Comparación física con `7d5f29c` | Casos ligero, masivo y Solar: CSV idénticos (12, 6 y 27 filas) |
| Encuentro cercano de planetas masivos | Evento y motivo registrados |
| Retiro de dos cuerpos fuera del dominio | Estados CSV, eventos y `fin=salida_del_dominio` correctos |
| Error numérico inyectado en prueba separada | Detiene el paso 0, conserva posiciones y registra `fin=error_numerico` |
| Error de escritura inducido | Registra `fin=error_escritura` en la bitácora disponible |
| Cierre de archivos | Ambos `ofstream` cerrados después de finalizar |
| Memoria dinámica | 100 ciclos con 2–5 planetas y perfil Solar: `new[]` y `delete[]` equilibrados |
| Ventana | Pausa, reinicio, nuevo sistema, cierre, 1× y 100× correctos |
| Comparación separada de pasos 3600/1800 s | Diferencia de 136 103 m tras 100 días, sin cambiar el paso del programa |

La prueba numérica extrema usa una configuración directa fuera de los rangos del menú para activar la protección; no representa un sistema físico admisible. El contador de memoria verifica específicamente arreglos, no todas las posibles fugas del proceso.

## Limitaciones físicas

El modelo es bidimensional, mantiene fija la estrella y omite fuerzas no gravitatorias. El paso fijo acumula error cerca de encuentros; la distancia mínima se estima con un segmento por paso. Los umbrales de encuentro y los límites de dominio son barreras numéricas artificiales. Un sistema masivo puede ser físicamente inestable aunque el integrador sea correcto. La exactitud astronómica de la tabla inicial del perfil Solar no se volvió a contrastar con JPL.

## Asistencia de IA

La visualización SFML fue desarrollada con asistencia de IA. Esta revisión también recibió asistencia de IA en la exportación, la coordinación, las comprobaciones numéricas, las pruebas y la documentación. Los requisitos y parámetros físicos proceden del proyecto; el equipo debe poder explicar y modificar el código presentado.
