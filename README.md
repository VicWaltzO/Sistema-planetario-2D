# Simulador Gravitatorio Planetario 2D

Proyecto didáctico de Fundamentos de Programación de la Universidad Nacional de Ingeniería (UNI). Genera una estrella fija y de dos a cinco planetas con condiciones iniciales reproducibles. El motor calcula su movimiento en dos dimensiones y exporta sus estados en unidades del Sistema Internacional. La ventana muestra los cuerpos y sus trayectorias recientes.

## Requisitos y compilación

En Windows 11 se utiliza GCC de MSYS2 UCRT64, CMake 3.28 o posterior y Ninja. La configuración intenta reutilizar SFML **3.1.0** si está disponible para el compilador elegido. En la primera configuración sin una instalación compatible, CMake necesita Git y acceso a Internet para descargar esa versión con `FetchContent`. La ventana usa Segoe UI de Windows. Se puede elegir otra fuente TTF mediante la variable de entorno `SIMULADOR_FUENTE`. [Documentación de SFML 3.1.0](https://www.sfml-dev.org/documentation/3.1.0/)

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

## Ejecución y controles

```powershell
.\build-e0\SimuladorGravitatorio.exe --planetas 4 --semilla 42 --modelo simplificado
.\build-e0\SimuladorGravitatorio.exe --sin-graficos --semilla 42 --modelo completo --pasos 243
.\build-e0\SimuladorGravitatorio.exe --ayuda
```

Los valores predeterminados son cinco planetas, modelo completo y una semilla tomada del reloj al iniciar. La semilla se muestra en la consola y en la ventana, y se guarda en la bitácora. Usa el mismo ejecutable, número de planetas y semilla para reproducir la generación. En Windows se aceptan semillas enteras de 0 a 4 294 967 295. El modo numérico admite hasta 8 760 pasos por defecto (365 días simulados), con parada anticipada si ocurre un encuentro o se agotan los planetas activos. `--pasos 0` guarda las condiciones iniciales.

| Tecla | Acción |
|---|---|
| Espacio | Pausar o reanudar |
| R | Reiniciar con nuevas posiciones angulares |
| M | Alternar el modelo y reiniciar con la misma semilla |
| Botón izquierdo y arrastre | Desplazar la vista libremente |
| Q / E | Alejar / acercar la cámara y cambiar el tamaño visible de los cuerpos |
| Esc | Cerrar y guardar el estado final |

Al pulsar **M** se reproducen las masas, posiciones y velocidades iniciales. Las aceleraciones se recalculan con las fuerzas del modelo seleccionado. La cámara parte centrada en el Sol. El arrastre desplaza todo el sistema y el zoom se aplica alrededor del centro de la ventana.

## Física e integración

El Sol permanece fijo en el origen. Cada planeta conserva su masa e ID. La semilla asigna al azar las cinco zonas radiales y genera un radio dentro de cada zona. Los radios iniciales abarcan de 0,55 a 3,40 UA y están separados por al menos 0,40 UA. Con `--planetas N` se activan los primeros N ID del catálogo. La semilla también determina el ángulo de cada planeta y su rapidez inicial, entre un 8 % y un 12 % por encima o por debajo de la rapidez circular. La velocidad es perpendicular al radio en el estado inicial. En los pasos siguientes la gravedad determina la dirección de la velocidad.

En el modelo completo, cada planeta recibe la atracción newtoniana de la estrella y de los demás planetas. El cálculo recorre cada pareja planetaria una vez y actualiza las dos contribuciones. El modelo simplificado conserva solo la atracción de la estrella. Velocity Verlet usa un paso fijo de 3 600 s. Primero predice todas las posiciones con la aceleración anterior, luego evalúa todas las aceleraciones en las posiciones nuevas y, finalmente, actualiza las velocidades con el promedio de ambas aceleraciones.

La estrella fija aproxima el problema y deja fuera el movimiento del baricentro. El modelo es plano y parte de órbitas no circulares con fases reproducibles. Para aislar el efecto de Júpiter, compara las variantes de cuatro y cinco planetas en el modelo completo con la misma semilla.

El motor examina el segmento de separación relativa durante cada paso. Los umbrales numéricos son 0,06 UA con el Sol y 0,03 UA entre planetas. Si varios pares cruzan su umbral, se registra el primer cruce estimado, junto con la menor separación estimada de ese par y su instante. La simulación conserva el último estado válido. La salida radial de 15 UA indica que un planeta abandonó el dominio de cálculo. Determinar si se desligó gravitacionalmente exige un análisis adicional.

## Resultados

Se crea una carpeta bajo `resultados/` relativa al directorio de ejecución. Su nombre contiene la semilla, la cantidad inicial de planetas, el modelo y un número de repetición. Cada carpeta contiene `planetas.csv` con los datos físicos de los planetas y `ejecucion.log` con la configuración y los incidentes. Cada reinicio abre su propia carpeta.

```text
tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,ax_m_s2,ay_m_s2,estado
```

El CSV tiene una sola cabecera. Las filas se ordenan por tiempo y luego por ID ascendente, del 1 para Mercurio al 5 para Júpiter. El separador de columnas es la coma y el separador decimal es el punto. Las magnitudes físicas se escriben en notación científica con 17 cifras significativas.

Con la ventana en marcha, el ritmo objetivo de 240 pasos de Verlet por segundo real produce una muestra cada 120 pasos, equivalentes a 0,5 s reales y 5 días simulados. El modo numérico conserva la separación de 120 pasos y avanza a la velocidad disponible. También se guardan el estado inicial, el final y una muestra cuando un planeta sale del dominio. La última fila de ese planeta queda marcada como `salida_del_dominio` y los demás conservan sus ID. Si coinciden varios motivos de registro se escribe una sola fila por planeta en ese paso.

Consulta el [CSV de ejemplo](ejemplos/resultados/semilla_42_p5_completo_2/planetas.csv), generado con cinco planetas, semilla 42 y 243 pasos, y el [reporte de implementación](REPORTE.md) para reproducir las pruebas.
