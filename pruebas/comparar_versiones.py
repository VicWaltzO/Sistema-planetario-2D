"""Compara el CSV actual con el ejecutable anterior para entradas equivalentes."""
import argparse
import csv
import math
from pathlib import Path
import subprocess
import tempfile

CASOS = {
    "ligero": ("1\n1\n3\n0.1 0.7\n1 1.5\n0.3 3\n", "1\n1\n3\n0.1\n0.7\n1\n1.5\n0.3\n3\n", 243),
    "masivo": ("1\n1\n3\n150 0.5\n150 0.53\n150 0.56\n", "1\n1\n3\n150\n0.5\n150\n0.53\n150\n0.56\n", 4000),
    "solar": ("2\n", "2\n", 240),
}


def leer(ruta):
    with ruta.open(newline="", encoding="utf-8") as archivo:
        return list(csv.DictReader(archivo))


def comparar(anterior, actual):
    for nombre, (entrada_anterior, entrada_actual, pasos) in CASOS.items():
        with tempfile.TemporaryDirectory() as temporal:
            raiz = Path(temporal)
            viejo, nuevo = raiz / "viejo", raiz / "nuevo"
            viejo.mkdir()
            nuevo.mkdir()
            proceso = subprocess.run([str(anterior)],
                                     input=f"3\n42\n{pasos}\n" + entrada_anterior + "0\n",
                                     cwd=viejo, text=True, capture_output=True, timeout=40)
            if not (viejo / "planetas_1.txt").exists():
                proceso = subprocess.run([str(anterior)],
                                         input=f"3\n42\n{pasos}\n" + entrada_actual + "0\n",
                                         cwd=viejo, text=True, capture_output=True, timeout=40)
            if not (viejo / "planetas_1.txt").exists():
                proceso = subprocess.run([str(anterior), "--sin-graficos", "--semilla", "42", "--pasos", str(pasos)],
                                         input=entrada_anterior, cwd=viejo, text=True, capture_output=True, timeout=40)
            assert proceso.returncode == 0, proceso.stdout + proceso.stderr
            proceso = subprocess.run([str(actual)],
                                     input=f"3\n42\n{pasos}\n" + entrada_actual + "0\n",
                                     cwd=nuevo, text=True, capture_output=True, timeout=40)
            assert proceso.returncode == 0, proceso.stdout + proceso.stderr
            ruta_anterior = viejo / "planetas_1.txt"
            if not ruta_anterior.exists():
                ruta_anterior = next((viejo / "resultados").glob("*/planetas.txt"))
            anteriores = leer(ruta_anterior)
            actuales = leer(nuevo / "planetas_1.txt")
            assert len(anteriores) == len(actuales), nombre
            peor = 0.0
            for a, b in zip(anteriores, actuales):
                assert a.keys() == b.keys()
                for clave in a:
                    if clave == "estado":
                        assert a[clave] == b[clave], (nombre, clave)
                    elif clave == "id":
                        assert int(a[clave]) == int(b[clave]), (nombre, clave)
                    else:
                        x, y = float(a[clave]), float(b[clave])
                        escala = max(abs(x), abs(y), 1e-20)
                        relativo = abs(x-y) / escala
                        peor = max(peor, relativo)
                        assert math.isclose(x, y, rel_tol=6e-11, abs_tol=1e-14), (nombre, clave, x, y)
            print(f"{nombre}: {len(actuales)} filas, desvío relativo máximo {peor:.3g}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("anterior", type=Path)
    parser.add_argument("actual", type=Path)
    argumentos = parser.parse_args()
    comparar(argumentos.anterior.resolve(strict=True), argumentos.actual.resolve(strict=True))
