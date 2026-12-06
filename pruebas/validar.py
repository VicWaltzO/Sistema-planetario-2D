"""Validacion del motor numerico y de los archivos exportados."""
import argparse
import csv
import math
from pathlib import Path
import subprocess
import tempfile

G, UA, MS = 6.67430e-11, 1.495978707e11, 1.98847e30
PASO = 3600
COLUMNAS = "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,rapidez_m_s,ax_m_s2,ay_m_s2,estado".split(",")


def ejecutar(exe, carpeta, planetas=None, pasos=1, entrada=None):
    raiz = carpeta / "resultados"
    antes = set(raiz.iterdir()) if raiz.exists() else set()
    if entrada is None:
        entrada = "2\n" if planetas is None else "\n".join(
            ["1", "1", str(len(planetas)), *(f"{m} {r}" for m, r in planetas)]) + "\n"
    proceso = subprocess.run([str(exe), "--sin-graficos", "--semilla", "42", "--pasos", str(pasos)],
                             input=entrada, cwd=carpeta, text=True, capture_output=True, timeout=40)
    assert proceso.returncode == 0, proceso.stdout + proceso.stderr
    nuevas = set(raiz.iterdir()) - antes
    assert len(nuevas) == 1
    return nuevas.pop(), proceso.stdout


def datos(ruta):
    with (ruta / "planetas.txt").open(newline="", encoding="utf-8") as archivo:
        lector = csv.DictReader(archivo)
        assert lector.fieldnames == COLUMNAS
        filas = list(lector)
    assert filas
    claves = [(float(f["tiempo_s"]), int(f["id"])) for f in filas]
    assert claves == sorted(set(claves))
    for fila in filas:
        assert 1 <= int(fila["id"]) <= 9
        assert fila["estado"] in {"activo", "salida_del_dominio"}
        assert all(math.isfinite(float(fila[c])) for c in COLUMNAS[:-1])
        v = math.hypot(float(fila["vx_m_s"]), float(fila["vy_m_s"]))
        assert math.isclose(v, float(fila["rapidez_m_s"]), rel_tol=2e-15)
    return filas


def comprobar_gravedad(filas):
    for fila in filas:
        x, y = float(fila["x_m"]), float(fila["y_m"])
        ax = ay = 0.0
        for fuente in filas:
            if fuente is fila:
                dx, dy, masa = -x, -y, MS
            else:
                dx = float(fuente["x_m"]) - x
                dy = float(fuente["y_m"]) - y
                masa = float(fuente["masa_kg"])
            factor = G * masa / math.hypot(dx, dy)**3
            ax += factor * dx
            ay += factor * dy
        assert math.isclose(ax, float(fila["ax_m_s2"]), rel_tol=2e-13, abs_tol=1e-17)
        assert math.isclose(ay, float(fila["ay_m_s2"]), rel_tol=2e-13, abs_tol=1e-17)


def validar(exe):
    ligeros = ((0.1, 0.7), (1, 1.5), (0.3, 3))
    masivos = ((150, 0.5), (150, 0.53), (150, 0.56))
    with tempfile.TemporaryDirectory() as tmp:
        carpeta = Path(tmp)
        ruta, _ = ejecutar(exe, carpeta, ligeros)
        filas = datos(ruta)
        antes = [f for f in filas if float(f["tiempo_s"]) == 0]
        despues = [f for f in filas if float(f["tiempo_s"]) == PASO]
        assert len(antes) == len(despues) == 3
        comprobar_gravedad(antes)
        comprobar_gravedad(despues)
        for previo, nuevo in zip(antes, despues):
            x, y = float(previo["x_m"]), float(previo["y_m"])
            vx, vy = float(previo["vx_m_s"]), float(previo["vy_m_s"])
            radio, rapidez = math.hypot(x, y), math.hypot(vx, vy)
            assert abs(x * vx + y * vy) < 2e-15 * radio * rapidez
            e = abs(rapidez**2 * radio / (G * MS) - 1)
            assert 0.02 - 1e-12 <= e <= 0.08 + 1e-12
            for p, v, a in (("x_m", "vx_m_s", "ax_m_s2"), ("y_m", "vy_m_s", "ay_m_s2")):
                p_esperada = float(previo[p]) + float(previo[v]) * PASO + 0.5 * float(previo[a]) * PASO**2
                v_esperada = float(previo[v]) + 0.5 * (float(previo[a]) + float(nuevo[a])) * PASO
                assert math.isclose(float(nuevo[p]), p_esperada, rel_tol=2e-14)
                assert math.isclose(float(nuevo[v]), v_esperada, rel_tol=2e-14)

        primera, _ = ejecutar(exe, carpeta, ligeros, pasos=243)
        segunda, _ = ejecutar(exe, carpeta, ligeros, pasos=243)
        assert (primera / "planetas.txt").read_bytes() == (segunda / "planetas.txt").read_bytes()
        assert sorted({float(f["tiempo_s"]) for f in datos(primera)}) == [0, 120*PASO, 240*PASO, 243*PASO]
        assert "fin=limite_de_pasos" in (primera / "ejecucion.txt").read_text()

        _, salida = ejecutar(exe, carpeta, ligeros, pasos=4000)
        assert "Fin: limite_de_pasos" in salida
        print("Sistema ligero: 4000 pasos sin incidente.")
        ruta, salida = ejecutar(exe, carpeta, masivos, pasos=4000)
        assert "Fin: encuentro_cercano" in salida
        assert "evento=encuentro_cercano" in (ruta / "ejecucion.txt").read_text()
        print("Sistema masivo: encuentro cercano detectado.")

        ruta, _ = ejecutar(exe, carpeta)
        assert len([f for f in datos(ruta) if float(f["tiempo_s"]) == 0]) == 9
        assert "perfil=sistema_solar" in (ruta / "ejecucion.txt").read_text()

        invalida = "9\n1\n0.2\n1\n1\n6\n2\n151 1\n1 0.1\n1 1\n0 2\n"
        _, salida = ejecutar(exe, carpeta, pasos=0, entrada=invalida)
        assert "Elija 1, 2 o 3" in salida and "Valor invalido" in salida
        assert "Ingrese un entero de 2 a 5" in salida and salida.count("Ingrese dos numeros") == 2
        for opciones in (("--semilla", "-1"), ("--semilla", "4294967296"),
                         ("--pasos", "1"), ("--desconocido",)):
            proceso = subprocess.run([str(exe), *opciones], cwd=carpeta, capture_output=True, text=True)
            assert proceso.returncode != 0 and "Error:" in proceso.stderr
    print("CSV, gravedad, Verlet, semilla, entradas invalidas y perfil solar: correctos.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ejecutable", type=Path)
    validar(parser.parse_args().ejecutable.resolve(strict=True))
