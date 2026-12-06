"""Prueba real de controles SFML en Windows: pausa, reinicio, nuevo sistema y salida."""
import ctypes
from ctypes import wintypes
from pathlib import Path
import subprocess
import sys
import tempfile
import time

TITULO = "Simulador Gravitatorio Planetario 2D"
WM_KEYDOWN, WM_KEYUP = 0x0100, 0x0101
TECLAS = {"espacio": 0x20, "r": 0x52, "n": 0x4E, "escape": 0x1B}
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
                tecla(hwnd, "espacio")
                time.sleep(0.2)
                tecla(hwnd, "espacio")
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

        with (carpeta / "salida2.txt").open("w") as salida:
            proceso = subprocess.Popen([str(exe), "--semilla", "43"], cwd=carpeta,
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
        assert any("fin=cierre_normal" in (p / "ejecucion.txt").read_text()
                   for p in (carpeta / "resultados").iterdir())
    print("Ventana y controles Espacio/R/N/Esc: correctos.")


if __name__ == "__main__":
    if sys.platform != "win32":
        raise SystemExit("Esta prueba requiere Windows.")
    probar(Path(sys.argv[1]).resolve(strict=True))
