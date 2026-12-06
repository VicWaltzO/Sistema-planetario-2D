# Simulador gravitatorio planetario 2D

Proyecto para Fundamentos de Programación en Física. El programa integra el movimiento de planetas en dos dimensiones alrededor de una estrella fija. Conserva la atracción entre planetas, muestra una ventana SFML y exporta datos en unidades del Sistema Internacional.

## Compilación en Windows

Se necesitan CMake, Ninja, GCC de MSYS2 UCRT64 y SFML 3.1.0. CMake descarga SFML si no la encuentra en el sistema; la primera configuración puede tardar. Desde PowerShell:

```powershell
Set-Location "C:\Users\vicve\Documents\ChatGPT\trabajitos\SimuladorGravitatorio"
$env:PATH = "C:\msys64\ucrt64\bin;$env:LOCALAPPDATA\Microsoft\WinGet\Links;$env:PATH"
cmake -S . -B build-e0 -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_BUILD_TYPE=Release -DSIMULADOR_GRAFICO=ON
cmake --build build-e0
.\build-e0\SimuladorGravitatorio.exe --semilla 42
```

Para ejecutar solo el motor numérico:

```powershell
cmake -S . -B build-numerico -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_BUILD_TYPE=Release -DSIMULADOR_GRAFICO=OFF
cmake --build build-numerico
.\build-numerico\SimuladorGravitatorio.exe --sin-graficos --semilla 42 --pasos 8760
```

`--ayuda` enumera los argumentos. `--pasos 0` exporta solo las condiciones iniciales. El programa muestra este menú:

```text
1. Configurar sistema planetario
2. Simular el Sistema Solar
3. Salir
```

En el modo manual se solicita la masa estelar entre **0,5 y 3 UMS**, la cantidad de planetas entre **2 y 5**, y luego una línea `masa distancia` por planeta. La masa planetaria puede estar entre **0 y 150 UMT**; la distancia inicial, entre **0,2 y 5 UA**. Usa punto decimal. Masa cero representa una partícula de prueba. El programa vuelve a pedir entradas fuera de esos rangos.

La opción 2 carga los ocho planetas y Plutón del perfil solar ya incluido en el proyecto. Usa una representación 2D de posiciones y velocidades heliocéntricas. La época indicada en los datos originales es `2026-12-03 00:00 TDB`; su exactitud astronómica no se ha vuelto a contrastar en esta refactorización.

## Controles de la ventana

Haz clic en la ventana para usar el teclado. **Espacio** pausa o reanuda; **R** reinicia la misma configuración y la misma semilla; **N** cierra la ventana y vuelve al menú; **S** o **Esc** guarda y sale. **1** elige velocidad ×1 y **2** elige ×100. El factor cambia los pasos calculados por segundo real; cada paso físico sigue midiendo 3 600 s. La ventana usa **Q/E** para alejar/acercar y arrastre con el botón izquierdo para mover la cámara. El zoom también modifica el tamaño visible de los cuerpos. Los tamaños y colores son ilustrativos, no proporcionales a los radios físicos.

## Modelo físico

Para cada planeta de posición `(x,y)` se calcula la aceleración del Sol con la ley de Newton y se suman las aceleraciones de los otros planetas. El Sol queda fijo en el origen. Todo el cálculo físico usa `double`. La integración usa **Velocity Verlet**, con paso fijo de **3 600 s**:

```text
x_nuevo = x + vx·dt + ½·ax·dt²
y_nuevo = y + vy·dt + ½·ay·dt²
v_nuevo = v + ½·(a_anterior + a_nueva)·dt
```

Primero se calculan las posiciones nuevas de **todos** los cuerpos; después, todas las aceleraciones nuevas; finalmente, las velocidades. La atracción planeta–planeta se aplica a cada pareja una sola vez.

En los sistemas manuales, `srand(semilla)` permite repetir ángulos y velocidades iniciales con el mismo ejecutable. Cada ángulo se sortea; la rapidez inicial se calcula con `sqrt(G·M·(1 ± e)/r)`, donde `e` se sortea entre 0,02 y 0,08 y el signo también se sortea. El vector velocidad es `(-sen(ángulo), cos(ángulo))` multiplicado por esa rapidez: estrictamente perpendicular al radio inicial. Esta `e` es una **referencia kepleriana de arranque**, no la excentricidad garantizada después de las perturbaciones mutuas. El integrador deja evolucionar libremente las órbitas.

El programa detiene una integración al detectar una separación menor que **0,06 UA** con la estrella o **0,03 UA** entre planetas. Calcula la menor distancia sobre el segmento de movimiento relativo aproximado durante el paso y conserva el último estado válido; no pretende calcular el instante exacto del cruce. Son **límites numéricos de seguridad**, no radios físicos. Un planeta que sobrepasa 15 UA en modo manual o 60 UA en el perfil solar se elimina; si salen todos, termina la simulación. La estrella fija, el modelo plano, los umbrales y los límites de dominio restringen la fidelidad física. Los sistemas de planetas masivos y cercanos pueden ser físicamente inestables; un paso demasiado grande también puede introducir error numérico. No se corrigen las órbitas para que parezcan estables.

## Resultados y pruebas

Cada ejecución crea una carpeta nueva en `resultados/`. `planetas.txt` es un **CSV** con cabecera, ordenado por tiempo e ID; contiene `tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,rapidez_m_s,ax_m_s2,ay_m_s2,estado`. Se registra el inicio, cada 120 pasos, la salida de un planeta y el estado final. `ejecucion.txt` contiene configuración, incidentes y el motivo final: encuentro cercano, salida del dominio, cierre voluntario, reinicio, nuevo sistema o límite de pasos. Ambos se escriben con `fstream`.

Para repetir la validación:

```powershell
python pruebas\validar.py build-numerico\SimuladorGravitatorio.exe
python pruebas\comparar_pasos.py build-numerico\SimuladorGravitatorio.exe
python pruebas\ventana.py build-e0\SimuladorGravitatorio.exe
```

La comparación de 1 800 s está en un script **separado**; el ejecutable final conserva 3 600 s. El código del curso está en `main.cpp` y `simulador.hpp`: contienen las ecuaciones, la exportación, la lectura de datos y el menú. La estructura `Ejecucion` reúne el simulador y los archivos abiertos; funciones convencionales deciden cuándo guardar las muestras. `visualizacion.hpp/.cpp` contienen solo SFML. No se incluye ningún `.cpp` desde otro archivo. Consulta [UML.md](UML.md) y [REPORTE.md](REPORTE.md) para la estructura y las pruebas.

## Asistencia de IA

La **sección gráfica `visualizacion.cpp/.hpp` fue desarrollada mediante IA** y se conservó con cambios mínimos para conectar los nuevos controles. También hubo asistencia de IA en la revisión y edición del motor físico, la entrada, la exportación, las pruebas y esta documentación. Las decisiones físicas, rangos y requisitos provienen de las indicaciones del proyecto; el código y los resultados se comprobaron mediante compilación y pruebas reproducibles. Se recomienda que el equipo explique y pueda modificar cada ecuación antes de presentar el proyecto.
