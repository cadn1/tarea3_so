import re
import subprocess
import sys


def comprobar(nombre, entradas, codigo, lineas, rango=None):
    resultado = subprocess.run(
        [sys.argv[1]],
        input="\n".join(entradas) + "\n",
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=10,
    )
    salida = resultado.stdout.splitlines()
    faltantes = [linea for linea in lineas if linea not in salida]
    if resultado.returncode != codigo or faltantes:
        raise SystemExit(
            f"{nombre}: entradas {entradas}, código esperado {codigo}, "
            f"real {resultado.returncode}, líneas faltantes {faltantes!r}\n"
            f"{resultado.stdout}"
        )

    observadas = [linea for linea in salida if linea in lineas]
    if rango is not None:
        generado = re.search(r"^TAMAÑO GENERADO: (\d+) KB$", resultado.stdout, re.MULTILINE)
        if generado is None or not rango[0] <= int(generado[1]) <= rango[1]:
            raise SystemExit(f"{nombre}: tamaño fuera de {rango}\n{resultado.stdout}")
        observadas.append(generado[0])
    print(f"{nombre} (código {resultado.returncode})")
    for linea in observadas:
        print(f"  {linea}")


def main():
    entero_invalido = "[!] ERROR: INGRESA UN ENTERO POSITIVO [!]."
    comprobar("disco no numérico", ["abc"], 1, [entero_invalido])
    comprobar("bloque cero", ["1", "0"], 1, [entero_invalido])
    comprobar("mínimo negativo", ["1", "4", "-1"], 1, [entero_invalido])
    comprobar("máximo con caracteres extra", ["1", "4", "1", "4x"], 1, [entero_invalido])
    comprobar("sin bloques completos", ["1", "2048"], 1,
              ["[!] ERROR: EL DISCO NO TIENE BLOQUES COMPLETOS [!]."])
    comprobar("rango invertido", ["1", "4", "5", "4"], 1,
              ["[!] ERROR: EL TAMAÑO MÍNIMO SUPERA AL MÁXIMO [!]."])
    comprobar("mecanismo desconocido", ["1", "4", "4", "4", "otro"], 1,
              ["[!] ERROR: ESCRIBE contigua, enlazada o indexada [!]."])

    fijo = ["1", "4", "4", "4"]
    comprobar("contigua con rango fijo", fijo + ["contigua"], 0,
              ["MECANISMO ELEGIDO: contigua", "RANGO DE TAMAÑOS DE ARCHIVO: 4 a 4 KB",
               "BLOQUE INICIAL: 0", "BLOQUE FINAL: 0", "BLOQUES ASIGNADOS: 1",
               "BLOQUES LIBRES: 255", "BLOQUES OCUPADOS: 1"], rango=(4, 4))
    comprobar("enlazada con rango fijo", fijo + ["enlazada"], 0,
              ["MECANISMO ELEGIDO: enlazada", "CADENA ASIGNADA: 0 → 1 → FIN",
               "BLOQUES ASIGNADOS: 2", "BLOQUES LIBRES: 254", "BLOQUES OCUPADOS: 2"],
              rango=(4, 4))
    comprobar("indexada con rango fijo", fijo + ["indexada"], 0,
              ["MECANISMO ELEGIDO: indexada", "BLOQUE ÍNDICE: 0", "BLOQUES DE DATOS: [1]",
               "BLOQUES ASIGNADOS: 2", "BLOQUES LIBRES: 254", "BLOQUES OCUPADOS: 2"],
              rango=(4, 4))
    comprobar("generación dentro del intervalo", ["1", "4", "5", "11", "contigua"], 0,
              ["RANGO DE TAMAÑOS DE ARCHIVO: 5 a 11 KB"], rango=(5, 11))


if __name__ == "__main__":
    main()
