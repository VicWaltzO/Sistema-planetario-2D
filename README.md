# Simulador gravitatorio planetario 2D

Proyecto de Fundamentos de Programación para Física. `main.cpp` y `simulador.hpp` contienen la física, el menú y la exportación. `visualizacion.cpp` y `visualizacion.hpp` contienen la ventana SFML; no se añadieron otros archivos académicos.

## Compilación y ejecución en Windows

Desde PowerShell, con CMake, Ninja y GCC de MSYS2 UCRT64 instalados:

```powershell
Set-Location "C:\Users\vicve\Documents\ChatGPT\trabajitos\SimuladorGravitatorio"
$env:PATH = "C:\msys64\ucrt64\bin;$env:LOCALAPPDATA\Microsoft\WinGet\Links;$env:PATH"
cmake -S . -B build-e0 -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_BUILD_TYPE=Release -DSIMULADOR_GRAFICO=ON
cmake --build build-e0
.\build-e0\SimuladorGravitatorio.exe
```

CMake usa SFML 3.1.0 instalada o la descarga durante la primera configuración. Para compilar sin ventana:

```powershell
cmake -S . -B build-numerico -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_BUILD_TYPE=Release -DSIMULADOR_GRAFICO=OFF
cmake --build build-numerico
.\build-numerico\SimuladorGravitatorio.exe
```

El ejecutable presenta este menú:

```text
1. Configurar sistema planetario
2. Simular el Sistema Solar
3. Experimento numerico sin graficos
0. Salir
```

La opción 3 pide una semilla entera, una cantidad de pasos de 0 a 1 000 000 y el tipo de sistema (manual o Solar). Esa semilla permite repetir el experimento con el mismo compilador y biblioteca C. La opción manual pide masa estelar de 0,5 a 3 UMS y entre 2 y 5 planetas. Para cada planeta se escriben **masa UMT y distancia UA en una misma línea**: 0 a 150 UMT y 0,2 a 5 UA. Se usa punto decimal; masa cero representa una partícula de prueba. Las entradas completas se comprueban con `istringstream`, pues debe rechazarse texto sobrante como `1 2 extra`. El fin de entrada termina el menú sin repetir preguntas indefinidamente.

El perfil Solar incluye ocho planetas y Plutón. Sus estados iniciales 2D son heliocéntricos de JPL Horizons para la época `2026-12-03 00:00 TDB`; la exactitud astronómica de esa tabla no se ha vuelto a contrastar en esta simplificación.

## Ventana

**Espacio** pausa; **R** reinicia la configuración y semilla; **N** vuelve al menú; **S** o **Esc** guarda y sale. Las teclas **1** y **2** seleccionan velocidades 1× y 100×. **Q/E** alejan o acercan la vista; el botón izquierdo del ratón arrastra la cámara. El zoom también escala el dibujo de los cuerpos. Los colores y tamaños son ilustrativos.

## Física

El Sol permanece fijo en el origen. La aceleración de cada planeta suma la gravedad del Sol y de todos los demás planetas. Los cálculos usan `double` y la ley de gravitación universal de Newton. Velocity Verlet usa un paso constante de 3600 s:

```text
r_nuevo = r + v·dt + ½·a·dt²
v_nuevo = v + ½·(a + a_nueva)·dt
```

Se calculan primero las posiciones nuevas de **todos** los planetas, luego todas las aceleraciones nuevas y por último sus velocidades. Antes de guardar el paso, `isfinite()` comprueba los tres resultados; si alguno es inválido, se detiene la integración y se conserva el último estado. En modo manual, `srand(semilla)` inicializa `rand()`. El ángulo inicial es aleatorio; la rapidez de referencia es `sqrt(G·M·(1 ± e)/r)`, con `e` entre 0,02 y 0,08 y signo aleatorio. La velocidad se dirige como `(-sen θ, cos θ)`, perpendicular al radio. Las perturbaciones posteriores pueden cambiar la excentricidad y producir encuentros.

El programa detiene la integración si durante un paso la separación estimada baja de 0,06 UA con la estrella o 0,03 UA entre planetas. Conserva el último estado válido. Estos son umbrales numéricos de seguridad, no radios físicos. Elimina planetas que superan 15 UA en sistemas manuales o 60 UA en el perfil Solar. Una inestabilidad puede surgir de las interacciones físicas; el paso fijo añade error numérico, especialmente cerca de encuentros; los umbrales y el dominio también pueden detener artificialmente una corrida. El modelo es plano y no permite que la estrella retroceda.

## Archivos y pruebas

Cada ejecución crea directamente en el directorio de trabajo un par nuevo `planetas_N.txt` y `ejecucion_N.txt`, comenzando en N=1. No sobrescribe pares previos. `planetas_N.txt` es CSV, ordenado por tiempo e ID, con masa, posición, velocidad, rapidez, aceleración y estado de cada planeta. Se registra el inicio, cada 120 pasos, una salida de dominio y el estado final. `ejecucion_N.txt` registra semilla, masa estelar, cantidad inicial, paso temporal, encuentros, salidas y motivo de fin. Distingue encuentro, salida de todos los cuerpos, error numérico, error de escritura, cierre voluntario y límite de pasos. Ambos se escriben con `ofstream` y `setprecision(10)`, comprobando apertura, escritura y cierre. Un error de archivo recuperable devuelve el programa al menú.

```powershell
python pruebas\validar.py build-numerico\SimuladorGravitatorio.exe
python pruebas\comparar_pasos.py build-numerico\SimuladorGravitatorio.exe
python pruebas\ventana.py build-e0\SimuladorGravitatorio.exe
g++ -std=c++17 -DSIMULADOR_SIN_MAIN main.cpp pruebas\memoria.cpp -o "$env:TEMP\simulador-memoria.exe"
& "$env:TEMP\simulador-memoria.exe"
g++ -std=c++17 -DSIMULADOR_SIN_MAIN main.cpp pruebas\estados.cpp -o "$env:TEMP\simulador-estados.exe"
$prueba = Join-Path $env:TEMP ([guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $prueba | Out-Null
Push-Location $prueba
& "$env:TEMP\simulador-estados.exe"
Pop-Location
```

`pruebas/comparar_versiones.py` compara esta versión con el ejecutable anterior, si se dispone de él. La prueba de 1800 s se ejecuta fuera del programa final. El [UML](UML.md) y el [reporte](REPORTE.md) describen la estructura y los resultados.

## Asistencia de IA

La visualización SFML se desarrolló con asistencia de IA. También hubo asistencia de IA en la revisión y modificación del motor físico, menú, exportación, pruebas y documentación. Los parámetros y criterios físicos fueron fijados por el proyecto; el equipo debe poder explicar las ecuaciones y las limitaciones durante la exposición.
