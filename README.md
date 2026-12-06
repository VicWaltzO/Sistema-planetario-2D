# Simulador Gravitatorio Planetario 2D

Proyecto didáctico de Fundamentos de Programación de la Universidad Nacional de Ingeniería (UNI). Simula una estrella fija y de cero a diez planetas configurados por terminal. Incluye un perfil del Sistema Solar con los ocho planetas y Plutón. El motor calcula el movimiento en dos dimensiones y exporta sus estados en unidades del Sistema Internacional.

## Requisitos y compilación

El proyecto usa C++17. Los comandos para Windows usan GCC de MSYS2 UCRT64, CMake 3.28 o posterior y Ninja. La configuración intenta reutilizar SFML **3.1.0** si está disponible para el compilador elegido. En la primera configuración sin una instalación compatible, CMake necesita Git y acceso a Internet para descargar esa versión con `FetchContent`. La ventana usa Segoe UI de Windows. Se puede elegir otra fuente TTF mediante la variable de entorno `SIMULADOR_FUENTE`. [Documentación de SFML 3.1.0](https://www.sfml-dev.org/documentation/3.1.0/)

Desde PowerShell, en la carpeta que contiene este README, ejecuta los comandos siguientes. Puedes abrir esa carpeta como proyecto en Visual Studio Code.

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:LOCALAPPDATA\Microsoft\WinGet\Links;$env:PATH"
cmake -S . -B build-e0 -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_BUILD_TYPE=Release
cmake --build build-e0
if ($LASTEXITCODE -eq 0) {
    .\build-e0\SimuladorGravitatorio.exe
}
```

Para compilar solo el motor numérico y la exportación, usa una carpeta de compilación diferente.

```powershell
cmake -S . -B build-numerico -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DSIMULADOR_GRAFICO=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-numerico
.\build-numerico\SimuladorGravitatorio.exe --sin-graficos --semilla 42 --pasos 243
```

## Configuración por terminal

Al iniciar el programa, introduce la masa de la estrella, la cantidad de planetas y un par de valores por línea para cada planeta. Usa un punto como separador decimal.

```text
Masa del Sol (UMS): 1
Cantidad de planetas: 3
Planeta 1 (UMT UA): 1 0.8
Planeta 2 (UMT UA): 15 1.5
Planeta 3 (UMT UA): 150 3
```

| Dato | Valores admitidos |
|---|---|
| Masa estelar en masas solares (UMS) | Mayor que 0 y hasta 3 |
| Cantidad de planetas | De 0 a 10. Con 0 se muestra solo el Sol. |
| Masa planetaria en masas terrestres (UMT) | De 0 a 400, incluidos ambos extremos |
| Distancia al Sol en unidades astronómicas (UA) | De 0,001 a 15, incluidos ambos extremos. El umbral de encuentro fija el mínimo. |

Los planetas de masa cero funcionan como partículas de prueba. El programa vuelve a pedir los datos inválidos y abre la ventana tras completar la configuración. Si no encuentra una distribución que deje al menos 0,03 UA entre los planetas, pide otra vez sus masas y distancias.

La semilla se muestra en la consola y en la ventana, y se guarda en la bitácora. Usa `--semilla 42` con el mismo ejecutable y los mismos datos para reproducir el primer sistema. Con esa opción, cada sistema nuevo incrementa la semilla. `--ayuda` muestra las opciones disponibles. `--sin-graficos` usa la misma entrada y ejecuta hasta 8 760 pasos por defecto, con parada anticipada ante un encuentro o cuando salen todos los planetas. `--pasos` ajusta ese límite para el modo numérico y `--pasos 0` guarda las condiciones iniciales.

## Sistema Solar

Escribe **S** y pulsa **Enter** cuando el programa pida la masa del Sol. El perfil carga los ocho planetas y Plutón con posiciones y velocidades heliocéntricas de JPL Horizons del **3 de diciembre de 2026 a las 00:00 TDB** (JD 2461377,5). Usa los centros de los cuerpos con IDs 199 a 999, centro solar `500@10` y eclíptica J2000. Las componentes X e Y se convierten de km y km/s a unidades del Sistema Internacional. [JPL Horizons](https://ssd.jpl.nasa.gov/horizons/)

El dominio de este perfil es de 60 UA para incluir a Plutón. Las trayectorias resultantes son una aproximación 2D con el Sol fijo y las masas de las fichas planetarias de la NASA. [Fichas planetarias de la NASA](https://nssdc.gsfc.nasa.gov/planetary/planetfact.html)

## Menú de la terminal

Cuando se abra la ventana del simulador, vuelve a la terminal y déjala activa para usar el menú. En Windows, pulsa una tecla del menú para ejecutar su acción de inmediato. En una terminal POSIX, pulsa la tecla y luego **Enter**. Usa **Enter** al escribir los parámetros de un sistema.

| Tecla | Acción |
|---|---|
| Espacio | Pausar o reanudar |
| R | Reiniciar el mismo sistema desde el tiempo cero, limpiar las estelas y abrir una nueva carpeta de resultados |
| N | Guardar la ejecución, cerrar la ventana y pedir en terminal la configuración de otro sistema |
| 1 / 2 / 3 / 4 / 5 | Seleccionar, respectivamente, ×0,1 / ×1 / ×2 / ×5 / ×10 |
| 9 | Seleccionar ×1000 |
| Esc | Guardar el estado final y salir del programa |

Cada sistema nuevo empieza en ×1. El factor aparece junto al tiempo simulado y ajusta la frecuencia de integración a partir de 240 pasos por segundo real. **R** conserva el factor seleccionado.

## Cámara y cierre en la ventana

Con la ventana gráfica activa, mantén pulsado el botón izquierdo y arrastra para desplazar la vista. Usa **Q** para alejar o **E** para acercar el zoom alrededor del centro de la ventana. El botón de cierre guarda la ejecución y sale del programa.

## Física e integración

El Sol permanece fijo en el origen. En la configuración manual, la semilla determina el ángulo inicial de cada planeta y su rapidez tangencial inicial, entre un 8 % y un 12 % por encima o por debajo de la rapidez circular calculada con la masa estelar elegida. Los ángulos iniciales respetan la separación mínima de 0,03 UA entre pares. Al pulsar **R**, el programa recupera las mismas masas, posiciones y velocidades iniciales.

Cada planeta recibe la atracción newtoniana de la estrella y de los demás planetas. El cálculo recorre cada pareja planetaria una vez y actualiza las dos contribuciones. Una partícula de prueba recibe las aceleraciones gravitatorias y su contribución a la aceleración de los demás cuerpos es cero. Velocity Verlet usa un paso fijo de 3 600 s. Primero predice todas las posiciones con la aceleración anterior, luego evalúa todas las aceleraciones en las posiciones nuevas y, finalmente, actualiza las velocidades con el promedio de ambas aceleraciones.

Consulta el [UML del simulador](UML.md) para ver cómo se distribuyen las responsabilidades en el código.

El motor examina el segmento de separación relativa durante cada paso. Los umbrales numéricos son 0,001 UA con el Sol y 0,03 UA entre planetas. Si varios pares cruzan su umbral, se registra el primer cruce estimado, junto con la menor separación estimada de ese par y su instante. La simulación conserva el último estado válido. El dominio de cálculo termina a 15 UA en la configuración manual y a 60 UA en el perfil del Sistema Solar.

## Resultados

Se crea una carpeta bajo `resultados/` relativa al directorio de ejecución. Su nombre sigue el formato `semilla_<semilla>_p<cantidad>_completo_<repetición>` o `sistema_solar_2026-12-03_<repetición>`. Cada carpeta contiene `planetas.txt` con los datos físicos en formato CSV y `ejecucion.txt` con la configuración, los incidentes y el motivo de cierre.

```text
tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,ax_m_s2,ay_m_s2,estado
```

El CSV tiene una sola cabecera. Las filas se ordenan por tiempo y luego por ID ascendente, según el orden de entrada de los planetas. El separador de columnas es la coma y el separador decimal es el punto. Las magnitudes físicas se escriben en notación científica con 17 cifras significativas.

En ambos modos se guarda una muestra cada 120 pasos, equivalentes a 5 días simulados, con cualquier velocidad temporal. También se guardan el estado inicial, el final y una muestra cuando un planeta sale del dominio. La última fila de ese planeta queda marcada como `salida_del_dominio` y los demás conservan sus ID. Si coinciden varios motivos de registro se escribe una sola fila por planeta en ese paso.

El [reporte de implementación original](REPORTE.md) describe la versión previa a la entrada manual de parámetros.
