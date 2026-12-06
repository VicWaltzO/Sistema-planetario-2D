"""Comprueba física, entradas y exportación del ejecutable académico."""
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
    antes = set(carpeta.glob("planetas_*.txt"))
    if entrada is None:
        inicio = ["3", "42", str(pasos), "2"] if planetas is None else [
            "3", "42", str(pasos), "1", "1", str(len(planetas)),
            *(valor for masa, radio in planetas for valor in (str(masa), str(radio)))]
        entrada = "\n".join(inicio) + "\n0\n"
    proceso = subprocess.run([str(exe)], input=entrada, cwd=carpeta,
                             text=True, capture_output=True, timeout=40)
    assert proceso.returncode == 0, proceso.stdout + proceso.stderr
    nuevos = set(carpeta.glob("planetas_*.txt")) - antes
    assert len(nuevos) == 1, (nuevos, proceso.stdout)
    csv_ruta = nuevos.pop()
    bitacora = carpeta / csv_ruta.name.replace("planetas_", "ejecucion_")
    assert bitacora.is_file()
    return csv_ruta, bitacora, proceso.stdout


def datos(ruta):
    with ruta.open(newline="", encoding="utf-8") as archivo:
        lector = csv.DictReader(archivo)
        assert lector.fieldnames == COLUMNAS
        filas = list(lector)
    assert filas
    claves = [(float(f["tiempo_s"]), int(f["id"])) for f in filas]
    assert len(claves) == len(set(claves))
    assert [t for t, _ in claves] == sorted(t for t, _ in claves)
    for fila in filas:
        assert 1 <= int(fila["id"]) <= 9
        assert fila["estado"] in {"activo", "salida_del_dominio"}
        assert all(math.isfinite(float(fila[c])) for c in COLUMNAS[:-1])
        v = math.hypot(float(fila["vx_m_s"]), float(fila["vy_m_s"]))
        assert math.isclose(v, float(fila["rapidez_m_s"]), rel_tol=2e-10)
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
        assert math.isclose(ax, float(fila["ax_m_s2"]), rel_tol=2e-9, abs_tol=1e-13)
        assert math.isclose(ay, float(fila["ay_m_s2"]), rel_tol=2e-9, abs_tol=1e-13)


def validar(exe):
    ligeros = ((0.1, 0.7), (1, 1.5), (0.3, 3))
    masivos = ((150, 0.5), (150, 0.53), (150, 0.56))
    with tempfile.TemporaryDirectory() as tmp:
        carpeta = Path(tmp)
        ruta, _, _ = ejecutar(exe, carpeta, ligeros)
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
            assert abs(x * vx + y * vy) < 2e-9 * radio * rapidez
            e = abs(rapidez**2 * radio / (G * MS) - 1)
            assert 0.02 - 1e-9 <= e <= 0.08 + 1e-9
            for p, v, a in (("x_m", "vx_m_s", "ax_m_s2"), ("y_m", "vy_m_s", "ay_m_s2")):
                p_esperada = float(previo[p]) + float(previo[v]) * PASO + 0.5 * float(previo[a]) * PASO**2
                v_esperada = float(previo[v]) + 0.5 * (float(previo[a]) + float(nuevo[a])) * PASO
                assert math.isclose(float(nuevo[p]), p_esperada, rel_tol=2e-9, abs_tol=1)
                assert math.isclose(float(nuevo[v]), v_esperada, rel_tol=2e-9, abs_tol=1e-5)

        primera, bitacora, _ = ejecutar(exe, carpeta, ligeros, pasos=243)
        segunda, _, _ = ejecutar(exe, carpeta, ligeros, pasos=243)
        assert primera.read_bytes() == segunda.read_bytes()
        assert sorted({float(f["tiempo_s"]) for f in datos(primera)}) == [0, 120*PASO, 240*PASO, 243*PASO]
        assert "fin=limite_de_pasos" in bitacora.read_text()
        copia = primera.read_bytes()
        _, _, salida = ejecutar(exe, carpeta, ligeros, pasos=4000)
        assert primera.read_bytes() == copia
        assert "Fin: limite_de_pasos" in salida
        print("Sistema ligero: 4000 pasos sin incidente; archivos previos preservados.")

        _, bitacora, salida = ejecutar(exe, carpeta, masivos, pasos=4000)
        assert "Fin: encuentro_cercano" in salida
        assert "evento=encuentro_cercano" in bitacora.read_text()
        print("Sistema masivo: encuentro cercano detectado.")

        ruta, bitacora, _ = ejecutar(exe, carpeta)
        assert len([f for f in datos(ruta) if float(f["tiempo_s"]) == 0]) == 9
        assert "planetas_iniciales=9" in bitacora.read_text()
        assert "masa_estelar_kg=" in bitacora.read_text()

        invalida = "9\n3\n-1\n4294967296\n42\n-1\n1000001\n0\n1\n0.2\n1\n1\n6\n2\n151\n1\n0.1\n1\n0\n2\n0\n"
        _, _, salida = ejecutar(exe, carpeta, pasos=0, entrada=invalida)
        assert salida.count("Ingrese un entero valido") >= 5
        assert salida.count("Valor invalido") >= 3
        for contenido in ("3\n", "1\n", "1\n1\n2\n", "3\n42\n0\n1\n1\n2\n0\n"):
            proceso = subprocess.run([str(exe)], input=contenido, cwd=carpeta,
                                     text=True, capture_output=True, timeout=5)
            assert proceso.returncode == 0
        bloqueada = carpeta / "bloqueada"
        bloqueada.mkdir()
        (bloqueada / "planetas_1.txt").mkdir()
        (bloqueada / "ejecucion_1.txt").mkdir()
        proceso = subprocess.run([str(exe)], input="3\n42\n0\n2\n0\n", cwd=bloqueada,
                                 text=True, capture_output=True, timeout=5)
        assert proceso.returncode == 0 and "No se pudieron abrir" in proceso.stderr
        assert proceso.stdout.count("Opcion:") == 2
    print("CSV, gravedad, Verlet, semilla, entradas invalidas y perfil solar: correctos.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ejecutable", type=Path)
    validar(parser.parse_args().ejecutable.resolve(strict=True))
