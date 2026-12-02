import re
import subprocess
import sys


def ejecutar(entradas, timeout, ejecutable=None):
    try:
        return subprocess.run(
            [ejecutable or sys.argv[1]],
            input="\n".join(entradas) + "\n",
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=timeout,
        )
    except subprocess.TimeoutExpired as error:
        raise SystemExit(f"Entradas {entradas}: se agotó la espera de {timeout} s") from error


def exigir(condicion, nombre, resultado):
    if not condicion:
        raise SystemExit(f"{nombre}: código {resultado.returncode}\n{resultado.stdout}")


def comprobarEntradaInvalida(nombre, entradas, mensaje):
    resultado = ejecutar(entradas, timeout=1.5)
    exigir(resultado.returncode == 1 and mensaje in resultado.stdout.splitlines()
           and "TIEMPO TRANSCURRIDO:" not in resultado.stdout, nombre, resultado)
    print(f"{nombre}: rechazo inmediato (código 1)")


def comprobarCiclo(mecanismo, bloque, rango, archivos, motivo, ocupados,
                   categoria="ESPACIO INSUFICIENTE", ejecutable=None):
    entradas = ["1", str(bloque), str(rango[0]), str(rango[1]), mecanismo]
    resultado = ejecutar(entradas, timeout=10, ejecutable=ejecutable)
    nombre = f"ciclo {mecanismo}, bloque {bloque} KB, rango {rango}"
    partes = re.split(r"^TIEMPO TRANSCURRIDO: (\d+\.\d+) s$",
                      resultado.stdout, flags=re.MULTILINE)
    tiempos = [float(valor) for valor in partes[1::2]]
    intentos = partes[2::2]
    exigir(resultado.returncode == 1 and len(tiempos) == len(archivos) + 1
           and all(abs(real - previsto * 2) <= 0.75
                   for previsto, real in enumerate(tiempos, start=1)), nombre, resultado)

    for identificador, (intento, bloques) in enumerate(zip(intentos, archivos), start=1):
        lineas = intento.splitlines()
        ids = re.findall(r"^ID DEL ARCHIVO: (\d+)$", intento, re.MULTILINE)
        tamanos = re.findall(r"^TAMAÑO DEL ARCHIVO: (\d+) KB$", intento, re.MULTILINE)
        exigir(ids == [str(identificador)] and len(tamanos) == 1
               and rango[0] <= int(tamanos[0]) <= rango[1]
               and all(linea in lineas for linea in bloques), nombre, resultado)

    final = intentos[-1]
    total = 1024 // bloque
    esperado = [motivo, f"MOTIVO DE FINALIZACIÓN: {categoria}", f"MECANISMO ELEGIDO: {mecanismo}",
                f"RANGO DE TAMAÑOS DE ARCHIVO: {rango[0]} a {rango[1]} KB",
                f"BLOQUES COMPLETOS: {total}", f"ARCHIVOS CREADOS: {len(archivos)}",
                f"BLOQUES LIBRES: {total - ocupados}", f"BLOQUES OCUPADOS: {ocupados}",
                f"ARCHIVOS EXISTENTES: {len(archivos)}", "ARCHIVOS ELIMINADOS: 0",
                f"UTILIZACIÓN DEL DISCO: {100 * ocupados / total:.3f} %",
                "FRAGMENTACIÓN EXTERNA FINAL: 0.000 %", "FRAGMENTACIÓN EXTERNA MÁXIMA: 0.000 %",
                "OPERACIONES DE ACCESO: 0", "TOTAL DE ACCESOS A BLOQUES: 0",
                "PROMEDIO DE ACCESOS A BLOQUES POR OPERACIÓN: 0.000", "NO HUBO ACCESOS A ARCHIVOS."]
    exigir("ID DEL ARCHIVO:" not in final and all(linea in final.splitlines() for linea in esperado),
           nombre, resultado)
    comprobarTiempoTotal(tiempos[-1], nombre, resultado)
    print(f"{nombre}: creaciones y fallo en {tiempos} s (código 1)")


def comprobarTiempoTotal(ultimoEvento, nombre, resultado):
    tiempo = re.search(r"^TIEMPO TOTAL DE SIMULACIÓN: (\d+\.\d+) s$",
                       resultado.stdout, re.MULTILINE)
    exigir(tiempo is not None and 0 <= float(tiempo[1]) - ultimoEvento <= 0.75, nombre, resultado)


def comprobarRegistroFragmentacion(ocupacion, nombre, resultado):
    salida = resultado.stdout
    eventos = re.findall(
        r"^(BLOQUE INICIAL|ID DEL ARCHIVO ELIMINADO|FRAGMENTACIÓN EXTERNA ACTUAL|"
        r"MAYOR TRAMO LIBRE): (\d+(?:\.\d+)?)", salida, re.MULTILINE)
    ids = iter(re.findall(r"^ID DEL ARCHIVO: (\d+)$", salida, re.MULTILINE))
    porcentajes = []
    tramos = []
    for tipo, valor in eventos:
        if tipo == "BLOQUE INICIAL":
            exigir(ocupacion[int(valor)] == 0, nombre, resultado)
            ocupacion[int(valor)] = int(next(ids))
        elif tipo == "ID DEL ARCHIVO ELIMINADO":
            ocupacion[ocupacion.index(int(valor))] = 0
        else:
            libres = ocupacion.count(0)
            mayor = max(map(len, "".join("L" if bloque == 0 else "O"
                                       for bloque in ocupacion).split("O")))
            if tipo == "FRAGMENTACIÓN EXTERNA ACTUAL":
                esperado = (1 - mayor / libres) * 100 if libres else 0
                exigir(abs(float(valor) - esperado) <= 0.0005, nombre, resultado)
                porcentajes.append(float(valor))
            else:
                exigir(int(valor) == mayor, nombre, resultado)
                tramos.append(int(valor))
    exigir(len(porcentajes) == len(tramos) == 20
           and f"FRAGMENTACIÓN EXTERNA FINAL: {porcentajes[-1]:.3f} %" in salida.splitlines()
           and f"FRAGMENTACIÓN EXTERNA MÁXIMA: {max(porcentajes):.3f} %" in salida.splitlines(),
           nombre, resultado)


def comprobarEliminacionesPeriodicas():
    resultado = ejecutar(["1", "64", "64", "64", "contigua"], timeout=46)
    salida = resultado.stdout
    nombre = "eliminaciones y accesos periódicos"
    creaciones = [float(tiempo) for tiempo in re.findall(
        r"^TIEMPO TRANSCURRIDO: (\d+\.\d+) s$", salida, re.MULTILINE)]
    eliminaciones = [float(tiempo) for tiempo in re.findall(
        r"^TIEMPO DE ELIMINACIÓN: (\d+\.\d+) s$", salida, re.MULTILINE)]
    accesos = [float(tiempo) for tiempo in re.findall(
        r"^TIEMPO DE ACCESO: (\d+\.\d+) s$", salida, re.MULTILINE)]
    exigir(resultado.returncode == 1 and len(creaciones) == 19 and len(eliminaciones) == 2
           and all(abs(real - previsto) <= 0.75
                   for real, previsto in zip(creaciones, range(2, 39, 2)))
           and all(abs(real - previsto) <= 0.75
                   for real, previsto in zip(eliminaciones, [30, 35]))
           and len(accesos) == 2 and all(abs(real - previsto) <= 0.75
                                        for real, previsto in zip(accesos, [30, 35])), nombre, resultado)

    eventos = re.findall(r"^ID DEL ARCHIVO( ELIMINADO| ACCEDIDO)?: (\d+)$", salida, re.MULTILINE)
    activos = set()
    siguiente = 1
    for tipo, valor in eventos:
        identificador = int(valor)
        if tipo == " ELIMINADO":
            exigir(identificador in activos, nombre, resultado)
            activos.remove(identificador)
        elif tipo == " ACCEDIDO":
            exigir(identificador in activos, nombre, resultado)
        else:
            exigir(identificador == siguiente, nombre, resultado)
            activos.add(identificador)
            siguiente += 1
    exigir(siguiente == 19 and len(activos) == 16
           and "ARCHIVOS CREADOS: 18" in salida.splitlines()
           and "ARCHIVOS ELIMINADOS: 2" in salida.splitlines()
           and "OPERACIONES DE ACCESO: 2" in salida.splitlines()
           and "TOTAL DE ACCESOS A BLOQUES: 2" in salida.splitlines()
           and "ARCHIVOS EXISTENTES: 16" in salida.splitlines()
           and "BLOQUES LIBRES: 0" in salida.splitlines()
           and "BLOQUES OCUPADOS: 16" in salida.splitlines()
           and "UTILIZACIÓN DEL DISCO: 100.000 %" in salida.splitlines()
           and "PROMEDIO DE ACCESOS A BLOQUES POR OPERACIÓN: 1.000" in salida.splitlines(),
           nombre, resultado)
    costos = re.findall(r"^ACCESOS A BLOQUES: (\d+)$", salida, re.MULTILINE)
    exigir(len(costos) == len(accesos) and sum(map(int, costos)) == 2, nombre, resultado)
    comprobarRegistroFragmentacion([0] * 16, nombre, resultado)
    comprobarTiempoTotal(creaciones[-1], nombre, resultado)
    orden = [tipo for tipo, _ in eventos]
    exigir(orden[14:17] == [" ELIMINADO", " ACCEDIDO", ""]
           and orden[19:22] == [" ELIMINADO", " ACCEDIDO", ""], nombre, resultado)
    posiciones = re.findall(r"^POSICIÓN LÓGICA: (\d+) bytes$", salida, re.MULTILINE)
    exigir(len(posiciones) == 2 and all(0 <= int(posicion) < 64 * 1024
                                       for posicion in posiciones), nombre, resultado)
    print(f"{nombre}: eliminaciones en {eliminaciones} s, accesos en {accesos} s y creaciones cada 2 s")


def main():
    entero_invalido = "[!] ERROR: INGRESA UN ENTERO POSITIVO [!]."
    comprobarEntradaInvalida("disco no numérico", ["abc"], entero_invalido)
    comprobarEntradaInvalida("bloque cero", ["1", "0"], entero_invalido)
    comprobarEntradaInvalida("mínimo negativo", ["1", "4", "-1"], entero_invalido)
    comprobarEntradaInvalida("máximo con caracteres extra", ["1", "4", "1", "4x"], entero_invalido)
    comprobarEntradaInvalida("sin bloques completos", ["1", "2048"],
                              "[!] ERROR: EL DISCO NO TIENE BLOQUES COMPLETOS [!].")
    comprobarEntradaInvalida("rango invertido", ["1", "4", "5", "4"],
                              "[!] ERROR: EL TAMAÑO MÍNIMO SUPERA AL MÁXIMO [!].")
    comprobarEntradaInvalida("mecanismo desconocido", ["1", "4", "4", "4", "otro"],
                              "[!] ERROR: ESCRIBE contigua, enlazada o indexada [!].")

    comprobarCiclo("contigua", 256, (512, 512),
                   [["BLOQUE INICIAL: 0", "BLOQUE FINAL: 1", "BLOQUES ASIGNADOS: 2"],
                    ["BLOQUE INICIAL: 2", "BLOQUE FINAL: 3", "BLOQUES ASIGNADOS: 2"]],
                   "[!] ERROR: ESPACIO CONTIGUO INSUFICIENTE. SE REQUIEREN 2 BLOQUES [!].", 4)
    comprobarCiclo("enlazada", 512, (512, 512),
                   [["CADENA ASIGNADA: 0 → 1 → FIN", "BLOQUES ASIGNADOS: 2"]],
                   "[!] ERROR: ESPACIO INSUFICIENTE PARA LA CADENA [!].", 2)
    comprobarCiclo("indexada", 512, (512, 512),
                   [["BLOQUE ÍNDICE: 0", "BLOQUES DE DATOS: [1]", "BLOQUES ASIGNADOS: 2"]],
                   "[!] ERROR: ESPACIO INSUFICIENTE PARA EL ÍNDICE Y LOS DATOS [!].", 2)
    comprobarCiclo("contigua", 1024, (5, 11),
                   [["BLOQUE INICIAL: 0", "BLOQUE FINAL: 0", "BLOQUES ASIGNADOS: 1"]],
                   "[!] ERROR: ESPACIO CONTIGUO INSUFICIENTE. SE REQUIEREN 1 BLOQUES [!].", 1)
    comprobarCiclo("indexada", 1, (257, 257), [],
                   "[!] ERROR: EL ARCHIVO SUPERA LA CAPACIDAD DE UN BLOQUE ÍNDICE [!].", 0,
                   categoria="LÍMITE DEL MECANISMO: CAPACIDAD DEL BLOQUE ÍNDICE")
    comprobarEliminacionesPeriodicas()
    if len(sys.argv) > 2:
        motivo = "MEMORIA INSUFICIENTE PARA ASIGNAR O REGISTRAR EL ARCHIVO"
        comprobarCiclo("contigua", 512, (512, 512),
                       [["BLOQUE INICIAL: 0", "BLOQUE FINAL: 0", "BLOQUES ASIGNADOS: 1"]],
                       f"[!] ERROR: {motivo} [!].", 1, categoria=motivo,
                       ejecutable=sys.argv[2])


if __name__ == "__main__":
    main()
