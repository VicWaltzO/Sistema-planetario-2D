"""Compara un mismo sistema con Velocity Verlet de 3600, 1800 y 900 s.

El ejecutable final permanece fijo en 3600 s. Los otros pasos se calculan aqui,
fuera del programa, a partir de exactamente sus mismas condiciones iniciales.
"""
import csv
import math
from pathlib import Path
import subprocess
import tempfile

G = 6.67430e-11
MASA_SOL = 1.98847e30


def aceleraciones(cuerpos):
    salida = []
    for i, cuerpo in enumerate(cuerpos):
        x, y = cuerpo[1:3]
        r2 = x*x + y*y
        factor = -G * MASA_SOL / (r2 * math.sqrt(r2))
        ax, ay = factor*x, factor*y
        for j, otro in enumerate(cuerpos):
            if i == j:
                continue
            dx, dy = otro[1]-x, otro[2]-y
            d2 = dx*dx + dy*dy
            factor = G * otro[0] / (d2 * math.sqrt(d2))
            ax += factor*dx
            ay += factor*dy
        salida.append((ax, ay))
    return salida


def integrar(iniciales, paso, duracion):
    cuerpos = [list(c) for c in iniciales]
    aceleracion = aceleraciones(cuerpos)
    for _ in range(duracion // paso):
        nuevos = []
        for cuerpo, (ax, ay) in zip(cuerpos, aceleracion):
            masa, x, y, vx, vy = cuerpo
            nuevos.append([masa, x + vx*paso + 0.5*ax*paso*paso,
                           y + vy*paso + 0.5*ay*paso*paso, vx, vy])
        aceleracion_nueva = aceleraciones(nuevos)
        for cuerpo, anterior, nueva in zip(nuevos, aceleracion, aceleracion_nueva):
            cuerpo[3] += 0.5*(anterior[0] + nueva[0])*paso
            cuerpo[4] += 0.5*(anterior[1] + nueva[1])*paso
        cuerpos, aceleracion = nuevos, aceleracion_nueva
    return cuerpos


def distancia_maxima(a, b):
    return max(math.hypot(x[1]-y[1], x[2]-y[2]) for x, y in zip(a, b))


def comparar(exe):
    duracion = 3600 * 2400
    with tempfile.TemporaryDirectory() as temporal:
        carpeta = Path(temporal)
        proceso = subprocess.run([str(exe), "--sin-graficos", "--semilla", "42", "--pasos", "2400"],
                                 cwd=carpeta, input="1\n1\n2\n0.1 0.7\n1 1.5\n",
                                 text=True, capture_output=True, timeout=40)
        assert proceso.returncode == 0, proceso.stdout + proceso.stderr
        ruta = next((carpeta / "resultados").iterdir()) / "planetas.txt"
        with ruta.open(newline="") as archivo:
            filas = list(csv.DictReader(archivo))
        iniciales = [[float(f[c]) for c in ("masa_kg", "x_m", "y_m", "vx_m_s", "vy_m_s")]
                     for f in filas if float(f["tiempo_s"]) == 0]
        final_programa = [[float(f[c]) for c in ("masa_kg", "x_m", "y_m", "vx_m_s", "vy_m_s")]
                          for f in filas if float(f["tiempo_s"]) == duracion]
        assert len(iniciales) == len(final_programa) == 2
        p3600 = integrar(iniciales, 3600, duracion)
        p1800 = integrar(iniciales, 1800, duracion)
        p900 = integrar(iniciales, 900, duracion)
        error_programa = distancia_maxima(final_programa, p3600)
        diferencia = distancia_maxima(p3600, p1800)
        error3600 = distancia_maxima(p3600, p900)
        error1800 = distancia_maxima(p1800, p900)
        assert error_programa < 0.1
        assert diferencia > 0 and error1800 < error3600
        print(f"Duracion: 100 dias; diferencia 3600/1800 s: {diferencia:.3f} m")
        print(f"Frente a 900 s: 3600 s = {error3600:.3f} m, 1800 s = {error1800:.3f} m")
        print(f"Programa frente a replica de 3600 s: {error_programa:.6f} m")


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ejecutable", type=Path)
    comparar(parser.parse_args().ejecutable.resolve(strict=True))
