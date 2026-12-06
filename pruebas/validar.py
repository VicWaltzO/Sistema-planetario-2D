"""Pruebas del ejecutable numérico con la biblioteca estándar de Python."""

import argparse
import csv
import math
from pathlib import Path
import re
import subprocess
import tempfile

G = 6.67430e-11
UA = 1.495978707e11
MASA_SOL = 1.98847e30
MASA_TIERRA = 5.9722e24
PLANETAS = ((0.0553, 0.3871), (0.815, 0.7233), (1.0, 1.0), (0.107, 1.5237), (317.83, 3.5))
PERFIL_SOLAR = ("Mercurio", "Venus", "Tierra", "Marte", "Jupiter", "Saturno", "Urano", "Neptuno", "Pluton")
PASO = 3600
PASOS_ENTRE_REGISTROS = 120
COLUMNAS = "tiempo_s,id,masa_kg,x_m,y_m,vx_m_s,vy_m_s,ax_m_s2,ay_m_s2,estado".split(",")


def ejecutar(exe, carpeta, semilla=42, planetas=PLANETAS[:3], pasos=1):
    resultados = carpeta / "resultados"
    anteriores = set(resultados.iterdir()) if resultados.is_dir() else set()
    argumentos = ["--sin-graficos", "--semilla", str(semilla), "--pasos", str(pasos)]
    if planetas is None:
        entrada = "S\n"
        prefijo = "sistema_solar_2026-12-03_"
    else:
        filas = ["1", str(len(planetas)), *(f"{masa} {radio}" for masa, radio in planetas)]
        entrada = "\n".join(filas) + "\n"
        prefijo = f"semilla_{semilla}_p{len(planetas)}_completo_"
    proceso = subprocess.run([exe, *argumentos], cwd=carpeta, input=entrada,
                             capture_output=True, text=True, timeout=30)
    assert proceso.returncode == 0, proceso.stdout + proceso.stderr
    assert "resultados en" in proceso.stdout
    nuevas = set(resultados.iterdir()) - anteriores
    assert len(nuevas) == 1
    ruta = nuevas.pop()
    assert ruta.name.startswith(prefijo)
    return ruta


def leer_csv(carpeta):
    assert {archivo.name for archivo in carpeta.iterdir()} == {"planetas.txt", "ejecucion.txt"}
    por_id = {}
    anterior = (-1, 0)
    with (carpeta / "planetas.txt").open(encoding="ascii", newline="") as archivo:
        lector = csv.reader(archivo)
        assert next(lector) == COLUMNAS
        for fila in lector:
            assert len(fila) == len(COLUMNAS)
            estado = tuple(float(celda) for celda in fila[:-1])
            tiempo, id_cuerpo = estado[0], int(fila[1])
            assert all(math.isfinite(celda) for celda in estado)
            assert 1 <= id_cuerpo <= 10 and anterior < (tiempo, id_cuerpo)
            assert tiempo % PASO == 0 and fila[-1] in {"activo", "salida_del_dominio"}
            filas = por_id.setdefault(id_cuerpo, [])
            if filas:
                assert filas[-1][-1] == "activo" and filas[0][2] == estado[2]
            filas.append((*estado, fila[-1]))
            anterior = tiempo, id_cuerpo
    return por_id


def comprobar_aceleraciones(estados):
    for estado in estados:
        fuentes = [(MASA_SOL, 0, 0)]
        fuentes.extend(otro[2:5] for otro in estados if otro[1] != estado[1])
        x, y = estado[3:5]
        fuerzas_x = []
        fuerzas_y = []
        for masa, fuente_x, fuente_y in fuentes:
            dx, dy = fuente_x - x, fuente_y - y
            coeficiente = G * masa / math.hypot(dx, dy) ** 3
            fuerzas_x.append(dx * coeficiente)
            fuerzas_y.append(dy * coeficiente)
        ax, ay = estado[7:9]
        assert math.isclose(ax, math.fsum(fuerzas_x), rel_tol=4e-13, abs_tol=1e-17)
        assert math.isclose(ay, math.fsum(fuerzas_y), rel_tol=4e-13, abs_tol=1e-17)


def comprobar_verlet(exe, carpeta):
    comienzo, fin = zip(*leer_csv(ejecutar(exe, carpeta)).values())
    assert [comienzo[0][0], fin[0][0]] == [0, PASO]
    comprobar_aceleraciones(comienzo)
    comprobar_aceleraciones(fin)
    for anterior, nueva in zip(comienzo, fin):
        for x, v, a in ((3, 5, 7), (4, 6, 8)):
            posicion = anterior[x] + anterior[v] * PASO + 0.5 * anterior[a] * PASO**2
            velocidad = anterior[v] + 0.5 * (anterior[a] + nueva[a]) * PASO
            assert math.isclose(nueva[x], posicion, rel_tol=1e-14, abs_tol=1e-6)
            assert math.isclose(nueva[v], velocidad, rel_tol=1e-14, abs_tol=1e-9)


def comprobar_generacion(exe, carpeta):
    angulos_primer_planeta = set()
    datos = tuple((0.0 if i == 0 else 1.0, 0.8 + i * 0.45) for i in range(10))
    for semilla in range(1, 11):
        planetas = datos[:semilla]
        ruta = ejecutar(exe, carpeta, semilla, planetas, pasos=0)
        filas = leer_csv(ruta)
        assert set(filas) == set(range(1, len(planetas) + 1))
        bitacora = (ruta / "ejecucion.txt").read_text(encoding="utf-8")
        assert float(re.search(r"^masa_sol_kg=(\S+)", bitacora, re.M)[1]) == MASA_SOL
        posiciones = []
        for id_cuerpo, (masa, radio_ua) in enumerate(planetas, start=1):
            assert f" nombre=Planeta {id_cuerpo}\n" in bitacora
            fila, = filas[id_cuerpo]
            assert fila[0] == 0 and fila[2] == masa * MASA_TIERRA
            x, y, vx, vy = fila[3:7]
            radio, rapidez = math.hypot(x, y), math.hypot(vx, vy)
            assert math.isclose(radio / UA, radio_ua, rel_tol=1e-14)
            assert all(math.hypot(x - ox, y - oy) >= 0.03 * UA for ox, oy in posiciones)
            posiciones.append((x, y))
            factor = rapidez / math.sqrt(G * MASA_SOL / radio)
            assert 0.08 - 1e-14 <= abs(factor - 1) <= 0.12 + 1e-14
            assert abs(x * vx + y * vy) <= 1e-15 * radio * rapidez
            assert x * vy - y * vx > 0
            if id_cuerpo == 1:
                angulos_primer_planeta.add(math.atan2(y, x))
    assert len(angulos_primer_planeta) == 10
    assert leer_csv(ejecutar(exe, carpeta, planetas=(), pasos=0)) == {}


def comprobar_perfil_solar(exe, carpeta):
    ruta = ejecutar(exe, carpeta, planetas=None, pasos=243)
    datos = leer_csv(ruta)
    assert set(datos) == set(range(1, 10))
    bitacora = (ruta / "ejecucion.txt").read_text(encoding="utf-8")
    assert "epoca_horizons=2026-12-03 00:00 TDB" in bitacora
    for id_cuerpo, nombre in enumerate(PERFIL_SOLAR, start=1):
        assert f"cuerpo={id_cuerpo} categoria=planeta nombre={nombre}\n" in bitacora
        assert datos[id_cuerpo][-1][0] == 243 * PASO
    assert math.hypot(*datos[9][0][3:5]) > 15 * UA


def comprobar_exportacion(exe, carpeta):
    primera = ejecutar(exe, carpeta, pasos=243)
    segunda = ejecutar(exe, carpeta, pasos=243)
    assert primera != segunda
    assert (primera / "planetas.txt").read_bytes() == (segunda / "planetas.txt").read_bytes()
    for filas in leer_csv(primera).values():
        assert [fila[0] for fila in filas] == [0, 432000, 864000, 874800]
    bitacora = (primera / "ejecucion.txt").read_text(encoding="utf-8")
    assert "fin=limite_de_pasos" in bitacora
    assert "pasos_por_registro=120" in bitacora
    # La salida normal permite volver a abrir, mover y leer todos los archivos.
    segunda.rename(carpeta / "resultados_cerrados")
    assert (carpeta / "resultados_cerrados" / "planetas.txt").is_file()
    bloqueo = carpeta / "bloqueo"
    bloqueo.mkdir()
    (bloqueo / "resultados").write_text("archivo que impide crear el directorio")
    proceso = subprocess.run([exe, "--sin-graficos", "--pasos", "0"], cwd=bloqueo,
                             input="S\n", capture_output=True, text=True)
    assert proceso.returncode != 0 and "Error:" in proceso.stderr


def comprobar_estabilidad(exe, carpeta):
    pasos = 24 * 365 * 12
    for semilla in (3, 11, 42):
        ruta = ejecutar(exe, carpeta, semilla=semilla, planetas=PLANETAS, pasos=pasos)
        bitacora = (ruta / "ejecucion.txt").read_text(encoding="utf-8")
        motivo, tiempo = re.search(r"^fin=(\S+) tiempo_s=(\S+)", bitacora, re.M).groups()
        tiempo = float(tiempo)
        assert 0 < tiempo <= pasos * PASO
        if motivo == "limite_de_pasos":
            assert tiempo == pasos * PASO
        if motivo == "encuentro_cercano":
            cruce, minimo = re.search(r"tiempo_cruce_estimado_s=(\S+) tiempo_minimo_estimado_s=(\S+)", bitacora).groups()
            assert tiempo <= float(cruce) <= float(minimo) <= tiempo + PASO
        por_id = leer_csv(ruta)
        assert len(por_id) == 5
        assert all(filas[-1][0] == tiempo for filas in por_id.values() if filas[-1][-1] == "activo")
        print(f"Semilla {semilla}: {motivo}, {tiempo / PASO:.0f} pasos.")


def comprobar_efecto_jupiter(exe, carpeta):
    pasos = 243
    con_jupiter = leer_csv(ejecutar(exe, carpeta, planetas=PLANETAS, pasos=pasos))
    sin_masa_jupiter = PLANETAS[:-1] + ((0.0, PLANETAS[-1][1]),)
    sin_jupiter = leer_csv(ejecutar(exe, carpeta, planetas=sin_masa_jupiter, pasos=pasos))
    jupiter = con_jupiter[5][0]
    for id_cuerpo in range(1, 5):
        con, sin = con_jupiter[id_cuerpo][0], sin_jupiter[id_cuerpo][0]
        assert con[:7] == sin[:7]
        dx, dy = jupiter[3] - con[3], jupiter[4] - con[4]
        factor = G * jupiter[2] / math.hypot(dx, dy) ** 3
        for observado, esperado in ((con[7] - sin[7], dx * factor), (con[8] - sin[8], dy * factor)):
            assert math.isclose(observado, esperado, rel_tol=1e-11, abs_tol=1e-17)
    marte_con, marte_sin = con_jupiter[4][-1], sin_jupiter[4][-1]
    assert marte_con[0] == marte_sin[0] == pasos * PASO
    diferencia_km = math.hypot(marte_con[3] - marte_sin[3], marte_con[4] - marte_sin[4]) / 1000
    assert diferencia_km > 1
    print(f"Tras {pasos} pasos, la masa de Júpiter produce una diferencia de {diferencia_km:,.0f} km en Marte.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ejecutable", type=Path)
    argumentos = parser.parse_args()
    exe = argumentos.ejecutable.resolve(strict=True)
    with tempfile.TemporaryDirectory() as temporal:
        carpeta = Path(temporal)
        comprobar_verlet(exe, carpeta)
        comprobar_generacion(exe, carpeta)
        comprobar_exportacion(exe, carpeta)
        comprobar_perfil_solar(exe, carpeta)
        entrada_invalida = "4\n1\n11\n1\n401 1\n1 0\n1 1\n"
        prueba = subprocess.run([exe, "--sin-graficos", "--pasos", "0"], cwd=carpeta,
                                input=entrada_invalida, capture_output=True, text=True, timeout=10)
        assert prueba.returncode == 0, prueba.stderr
        for mensaje in ("menor o igual que 3 UMS", "entero entre 0 y 10",
                        "masa entre 0 y 400 UMT", "dentro del umbral de encuentro", "Pasos completados: 0"):
            assert mensaje in prueba.stdout, prueba.stdout
        for opciones in (["--semilla", "-1"], ["--semilla", "4294967296"], ["--pasos", "1"]):
            proceso = subprocess.run([exe, *opciones], cwd=carpeta, capture_output=True, text=True)
            assert proceso.returncode != 0 and "Error:" in proceso.stderr
        print("Gravedad, Velocity Verlet, generación, reproducibilidad, archivos y argumentos verificados.")
        comprobar_estabilidad(exe, carpeta)
        comprobar_efecto_jupiter(exe, carpeta)


if __name__ == "__main__":
    main()
