"""Prueba real de controles SFML en Windows."""
import ctypes
from ctypes import wintypes
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import re

TITULO = "Simulador Gravitatorio Planetario 2D"
WM_KEYDOWN, WM_KEYUP = 0x0100, 0x0101
TECLAS = {"espacio": 0x20, "r": 0x52, "n": 0x4E,
          "s": 0x53, "escape": 0x1B, "1": 0x31, "2": 0x32}
user32 = ctypes.windll.user32
user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]


def ventana_de(pid):
    encontrados = []
    funcion = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    def visitar(hwnd, _):
        proceso = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(proceso))
        if proceso.value == pid:
            titulo = ctypes.create_unicode_buffer(256)
            user32.GetWindowTextW(hwnd, titulo, 256)
            if titulo.value == TITULO:
                encontrados.append(hwnd)
        return True

    user32.EnumWindows(funcion(visitar), 0)
    return encontrados[0] if encontrados else None


def esperar_ventana(proceso):
    for _ in range(100):
        hwnd = ventana_de(proceso.pid)
        if hwnd:
            return hwnd
        if proceso.poll() is not None:
            raise AssertionError(f"La ventana no abrio; salida {proceso.returncode}")
        time.sleep(0.1)
    raise AssertionError("La ventana SFML no aparecio en 10 segundos")


def tecla(hwnd, nombre):
    codigo = TECLAS[nombre]
    assert user32.PostMessageW(hwnd, WM_KEYDOWN, codigo, 0)
    assert user32.PostMessageW(hwnd, WM_KEYUP, codigo, 0)


def medir_velocidad(exe, tecla_velocidad):
    with tempfile.TemporaryDirectory() as tmp:
        carpeta = Path(tmp)
        with (carpeta / "salida.txt").open("w") as salida:
            proceso = subprocess.Popen([str(exe), "--semilla", "42"], cwd=carpeta,
                                       stdin=subprocess.PIPE, stdout=salida, stderr=subprocess.STDOUT,
                                       text=True)
            try:
                proceso.stdin.write("2\n")
                proceso.stdin.flush()
                hwnd = esperar_ventana(proceso)
                tecla(hwnd, tecla_velocidad)
                time.sleep(0.5)
                tecla(hwnd, "espacio")
                time.sleep(0.1)
                tecla(hwnd, "s")
                assert proceso.wait(timeout=10) == 0
            finally:
                if proceso.poll() is None:
                    proceso.kill()
                    proceso.wait()
        bitacora = (next((carpeta / "resultados").iterdir()) / "ejecucion.txt").read_text()
        return float(re.search(r"fin=cierre_normal tiempo_s=(\S+)", bitacora)[1]) / 3600


def probar(exe):
    with tempfile.TemporaryDirectory() as tmp:
        carpeta = Path(tmp)
        with (carpeta / "salida.txt").open("w") as salida:
            proceso = subprocess.Popen([str(exe), "--semilla", "42"], cwd=carpeta,
                                       stdin=subprocess.PIPE, stdout=salida, stderr=subprocess.STDOUT,
                                       text=True)
            try:
                proceso.stdin.write("2\n3\n")
                proceso.stdin.flush()
                hwnd = esperar_ventana(proceso)
                tecla(hwnd, "1")
                tecla(hwnd, "espacio")
                time.sleep(0.2)
                tecla(hwnd, "2")
                tecla(hwnd, "espacio")
                time.sleep(0.2)
                tecla(hwnd, "r")
                time.sleep(0.4)
                assert len(list((carpeta / "resultados").iterdir())) == 2
                tecla(hwnd, "n")
                assert proceso.wait(timeout=10) == 0
            finally:
                if proceso.poll() is None:
                    proceso.kill()
                    proceso.wait()
        bitacoras = [(p / "ejecucion.txt").read_text() for p in (carpeta / "resultados").iterdir()]
        assert any("fin=reinicio" in b for b in bitacoras)
        assert any("fin=nuevo_sistema" in b for b in bitacoras)
        salida_texto = (carpeta / "salida.txt").read_text()
        assert "Simulacion pausada" in salida_texto
        assert "Simulacion reanudada" in salida_texto
        assert "Velocidad 1x" in salida_texto and "Velocidad 100x" in salida_texto
        archivos = sorted((carpeta / "resultados").iterdir())
        primeras_filas = [(p / "planetas.txt").read_text().splitlines()[1:10] for p in archivos]
        assert primeras_filas[0] == primeras_filas[1]

        with (carpeta / "salida2.txt").open("w") as salida:
            proceso = subprocess.Popen([str(exe), "--semilla", "43"], cwd=carpeta,
                                       stdin=subprocess.PIPE, stdout=salida, stderr=subprocess.STDOUT,
                                       text=True)
            try:
                proceso.stdin.write("2\n")
                proceso.stdin.flush()
                hwnd = esperar_ventana(proceso)
                tecla(hwnd, "s")
                assert proceso.wait(timeout=10) == 0
            finally:
                if proceso.poll() is None:
                    proceso.kill()
                    proceso.wait()
        assert any("fin=cierre_normal" in (p / "ejecucion.txt").read_text()
                   for p in (carpeta / "resultados").iterdir())

        with (carpeta / "salida3.txt").open("w") as salida:
            proceso = subprocess.Popen([str(exe), "--semilla", "44"], cwd=carpeta,
                                       stdin=subprocess.PIPE, stdout=salida, stderr=subprocess.STDOUT,
                                       text=True)
            try:
                proceso.stdin.write("2\n")
                proceso.stdin.flush()
                hwnd = esperar_ventana(proceso)
                tecla(hwnd, "escape")
                assert proceso.wait(timeout=10) == 0
            finally:
                if proceso.poll() is None:
                    proceso.kill()
                    proceso.wait()

        with (carpeta / "salida4.txt").open("w") as salida:
            proceso = subprocess.Popen([str(exe), "--semilla", "42"], cwd=carpeta,
                                       stdin=subprocess.PIPE, stdout=salida, stderr=subprocess.STDOUT,
                                       text=True)
            try:
                proceso.stdin.write("1\n1\n2\n0.1 0.7\n1 1.5\n")
                proceso.stdin.flush()
                hwnd = esperar_ventana(proceso)
                tecla(hwnd, "s")
                assert proceso.wait(timeout=10) == 0
            finally:
                if proceso.poll() is None:
                    proceso.kill()
                    proceso.wait()
        assert any("perfil=manual" in (p / "ejecucion.txt").read_text()
                   for p in (carpeta / "resultados").iterdir())

    normal = medir_velocidad(exe, "1")
    rapido = medir_velocidad(exe, "2")
    assert normal > 0 and rapido > normal * 10, (normal, rapido)
    print(f"Ventana y controles 1x/100x, Espacio, R, N, S y Esc: correctos. "
          f"Pasos en 0.5 s: {normal:.0f} frente a {rapido:.0f}.")


if __name__ == "__main__":
    if sys.platform != "win32":
        raise SystemExit("Esta prueba requiere Windows.")
    probar(Path(sys.argv[1]).resolve(strict=True))
