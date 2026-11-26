# Reporte de implementación

## Alcance

El programa genera un perfil solar reproducible con masas fijas, velocidades iniciales tangenciales no circulares y Júpiter a 3,5 UA. Integra con Velocity Verlet y conserva los controles de encuentros y salidas del dominio. Exporta los estados de todos los planetas a un CSV y permite desplazar la cámara y cambiar la escala de las órbitas y de los cuerpos visibles.

La carpeta de trabajo no contenía el simulador previo mencionado en el encargo. El proyecto se creó en `SimuladorGravitatorio/` y sigue la configuración oficial de SFML con `FetchContent`. [Plantilla oficial de CMake de SFML](https://github.com/SFML/cmake-sfml-project)

## Compilación y tamaño

Compilación verificada en Windows 11 con GCC 16.2.0 de MSYS2 UCRT64, CMake 4.2.3 y Ninja 1.13.2. Se construyó la versión gráfica en Release desde la etiqueta **3.1.0** de SFML y la versión numérica sin SFML en Debug. La validación adicional de memoria se compiló con MSVC 2022 x64.

| Archivo | Líneas físicas, incluidos comentarios y espacios en blanco |
|---|---:|
| `main.cpp` | 955 |
| `CMakeLists.txt` | 36 |
| `pruebas/validar.py` | 203 |
| `pruebas/memoria.cpp` | 52 |

## Física

| Comprobación ejecutada | Resultado |
|---|---|
| Finitud, dirección y componentes de la aceleración | Las aceleraciones iniciales y del primer paso coincidieron con un cálculo independiente en ambos modelos. En el simplificado, el producto escalar de la posición y la aceleración fue negativo para todos los planetas probados. |
| Interacción entre planetas y Velocity Verlet | Ambos modelos partieron de las mismas masas, posiciones y velocidades, con aceleraciones distintas. Las posiciones y velocidades del primer paso coincidieron con las dos ecuaciones de Verlet para todos los cuerpos probados. |
| Generación y semilla | Se verificaron masas y distancias fijas, velocidades iniciales tangenciales y diferencias de rapidez del 8 % al 12 % respecto a la circular en 16 semillas con 2 a 5 planetas. La prueba anterior exigía rapidez circular y fallaba con el cambio a órbitas no circulares. |
| Influencia de Júpiter | Con semilla 42 y modelos completos de cuatro y cinco planetas, se comprobó que la diferencia de aceleración inicial de cada planeta interior coincide con la contribución newtoniana de Júpiter. Después de 365 días, la posición de Marte difirió en aproximadamente 546 080 km. |
| Evolución orbital | Las semillas 3, 11 y 42 completaron 12 años simulados con cinco planetas. La mayor variación radial observada respecto al radio inicial fue del 60,112 %. En un caso adicional, con semilla 315, la simulación registró un encuentro entre Tierra y Marte y se detuvo en el último paso válido. |

## Memoria

La batería numérica con AddressSanitizer de MSVC terminó sin detectar accesos inválidos. La prueba de la CRT de depuración verificó el arreglo al reiniciar con 2 a 5 planetas y durante 12 años de simulación. La comparación del montón antes de crear el simulador y después de destruirlo dio un balance de cero bloques.

## Archivos

Se verificó un CSV por ejecución con estados exclusivamente planetarios, orden estricto por tiempo e ID, valores finitos y masas constantes. Para 243 pasos se obtuvieron cuatro grupos de cinco filas en 0, 432 000, 864 000 y 874 800 s simulados. Las ejecuciones repetidas crearon carpetas distintas y produjeron CSV idénticos. Fue posible mover la carpeta tras el cierre.

En tres pruebas controladas se colocó el planeta de ID 2 justo antes del límite radial, con velocidad de salida. La fila quedó intercalada entre las de los planetas 1 y 3 con estado `salida_del_dominio`, incluso cuando el evento coincidió con un registro periódico o con el cierre. Las muestras posteriores conservaron los ID 1 y 3. Los argumentos inválidos y una ruta que bloqueaba la creación de `resultados/` devolvieron un error. El [CSV de ejemplo](ejemplos/resultados/semilla_42_p5_completo_2/planetas.csv) se generó ejecutando la versión con SFML en modo numérico.

## Ventana SFML

| Comprobación ejecutada | Resultado |
|---|---|
| Apertura, cuerpos y estelas | Se observaron el Sol, los cinco planetas diferenciados y sus estelas en la ejecución con semilla 42. |
| Frecuencia de registro | Se midieron siete intervalos de escritura en tiempo real, entre 0,483 s y 0,516 s. Cada registro periódico avanzó exactamente 120 pasos de Verlet. |
| Zoom | Con la simulación pausada en 490,92 días, E aumentó el tamaño de los cuerpos y las distancias en pantalla. Q restauró la escala previa. El CSV fue idéntico al de una ejecución numérica de 11 782 pasos. |
| Cierre | **Esc** cerró la ventana y guardó el estado final. |

## Reproducción de las pruebas

La batería numérica requiere Python 3 y usa la biblioteca estándar. Ejecuta estos comandos desde la carpeta del proyecto con la ruta de UCRT64 configurada según el README.

```powershell
python pruebas/validar.py build-e0/SimuladorGravitatorio.exe
python pruebas/validar.py build-numerico/SimuladorGravitatorio.exe
```

Para repetir la prueba instrumentada con MSVC, usa un **x64 Native Tools Command Prompt** con AddressSanitizer instalado y una carpeta `build-numerico` existente.

```bat
cl /nologo /std:c++17 /utf-8 /EHsc /MTd /Zi /fsanitize=address /Fd:build-numerico\memoria-cl.pdb /Fo:build-numerico\memoria.obj /Fe:build-numerico\memoria.exe pruebas\memoria.cpp /link /PDB:build-numerico\memoria.pdb
build-numerico\memoria.exe
cl /nologo /std:c++17 /utf-8 /EHsc /MTd /Zi /fsanitize=address /Fd:build-numerico\simulador-asan-cl.pdb /Fo:build-numerico\simulador-asan.obj /Fe:build-numerico\simulador-asan.exe main.cpp /link /PDB:build-numerico\simulador-asan.pdb
python pruebas\validar.py build-numerico\simulador-asan.exe
```

## Errores pendientes y límites

El modelo es bidimensional, mantiene el Sol fijo y acerca a Júpiter de forma deliberada. Las fases y las velocidades elegidas por semilla pueden causar encuentros cercanos. Los retrasos de renderizado pueden aplazar una muestra en tiempo real y se conserva su paso exacto en tiempo simulado.
