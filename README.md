# Simulador de asignación de archivos en disco — Tarea 3 de Sistemas Operativos

Implementación en **C++17** de un simulador de asignación **contigua, enlazada e indexada**. El disco se representa mediante un vector de bloques en memoria. Durante la simulación se crean y eliminan archivos, se consultan posiciones lógicas y se registra el estado del espacio libre.

> **Modalidad.** Se ingresan los parámetros al inicio. A partir de ese momento, el simulador genera los eventos automáticamente.

## 1. Requisitos y compilación

- Sistema Unix/Linux con `g++` compatible con C++17, `make` y soporte para pthreads.
- Python 3 para las pruebas de integración. El simulador no requiere bibliotecas externas.

Desde la raíz del repositorio:

```bash
make
```

También se puede compilar directamente:

```bash
g++ -Wall -Wextra -std=c++17 src/main.cpp src/disco.cpp src/asignacion.cpp \
    src/acceso.cpp src/estadisticas.cpp -o simulador_so -lpthread
```

## 2. Cómo ejecutar el simulador

```bash
./simulador_so
```

El programa solicita un valor por línea, en este orden.

| Entrada | Significado |
|---|---|
| Tamaño del disco (MB) | Entero positivo. Se convierte a KB usando 1024 KB por MB. |
| Tamaño del bloque (KB) | Entero positivo. El disco debe contener al menos un bloque completo. |
| Tamaño mínimo de archivo (KB) | Entero positivo. |
| Tamaño máximo de archivo (KB) | Entero positivo, mayor o igual al mínimo. |
| Mecanismo de asignación | Escribir `contigua`, `enlazada` o `indexada`. |

### Ejemplo breve

```bash
printf '1\n256\n512\n512\ncontigua\n' | ./simulador_so
```

El disco tiene **4 bloques**. Los dos primeros archivos ocupan dos bloques cada uno y el tercer intento termina la simulación por falta de espacio, aproximadamente a los **6 segundos**.

### Ejemplo con eliminación y acceso

```bash
printf '1\n64\n64\n64\ncontigua\n' | ./simulador_so > simulacion.log 2>&1
```

Esta configuración alcanza los eventos de eliminación y acceso de los **30 y 35 segundos**. Los identificadores elegidos y las posiciones consultadas varían entre ejecuciones.

**Asignación enlazada**

```bash
printf '1\n32\n32\n32\nenlazada\n' | ./simulador_so
```

Cada archivo ocupa **2 bloques** porque el enlace de 4 bytes reduce la capacidad útil del primero. Se observan eliminaciones y accesos a los **30 y 35 segundos**. La consulta cuesta **1 o 2 accesos a bloques**, según el byte elegido.

**Asignación indexada**

```bash
printf '1\n32\n32\n32\nindexada\n' | ./simulador_so
```

Cada archivo ocupa **2 bloques**, uno de índice y otro de datos. Se observan eliminaciones y accesos a los **30 y 35 segundos**. Cada consulta cuesta **2 accesos a bloques**.

En ambos ejemplos, la simulación termina por falta de espacio cerca de los **38 segundos**, con **18 archivos creados, 2 eliminados y 16 existentes**.

## 3. Mecanismos de asignación

| Mecanismo | Cómo se asigna | Costo de acceso |
|---|---|---|
| Contigua | **First-Fit** toma el primer tramo libre de bloques consecutivos que alcanza para el archivo. | **1** acceso. Se suma el bloque lógico al bloque físico inicial. |
| Enlazada | Usa bloques libres que pueden estar separados. Cada bloque reserva **4 bytes** para el enlace al siguiente, incluido el último, que marca el fin de la cadena. | **Bloque lógico + 1** accesos. Se recorren los enlaces desde el primer bloque. |
| Indexada | Reserva **un bloque índice por archivo**, además de los bloques de datos. Cada referencia ocupa **4 bytes** en el índice. | **2** accesos. Se consulta el índice y luego el bloque de datos. |

La cantidad de bloques de datos se calcula redondeando hacia arriba el cociente entre el tamaño del archivo y la capacidad útil del bloque. En la asignación contigua e indexada, un bloque de datos utiliza toda su capacidad. En la enlazada se descuentan los 4 bytes del enlace antes de dividir.

## 4. Cómo leer los eventos y los resultados

| Evento | Frecuencia | Datos mostrados |
|---|---|---|
| Creación | Desde los **2 s**, cada **2 s**. | Tiempo, ID, tamaño y bloques asignados según el mecanismo. |
| Eliminación | Desde los **30 s**, cada **5 s**. | Tiempo e ID del archivo eliminado. Se liberan todos sus bloques, incluido su índice si corresponde. |
| Acceso | Desde los **30 s**, cada **5 s**. | Tiempo, ID, posición lógica en bytes, bloque lógico, desplazamiento, bloque físico y costo. |

Si coinciden, se ejecutan en el orden **eliminación → acceso → creación**. La eliminación y el acceso eligen al azar entre los archivos existentes y se omiten si el registro está vacío. Cada creación exitosa recibe un ID mayor que el anterior, incluso después de una eliminación.

Para un acceso, se elige un byte entre `0` y `tamaño en bytes − 1`. El cociente entero entre esa posición y la capacidad útil da el bloque lógico, numerado desde cero. El residuo da el desplazamiento en bytes dentro del bloque.

### Guardar y revisar el registro

```bash
grep -E 'TIEMPO DE|ID DEL ARCHIVO|MOTIVO DE FINALIZACIÓN' simulacion.log
less simulacion.log
```

## 5. Fragmentación y estadísticas

Después de cada creación o eliminación exitosa se muestran la fragmentación externa actual y el mayor tramo libre. El simulador conserva el máximo observado.

| Métrica | Cálculo |
|---|---|
| Fragmentación externa | `(1 − mayor tramo libre / bloques libres) × 100`. Si no hay bloques libres, vale `0 %`. |
| Utilización del disco | `bloques ocupados / bloques completos × 100`. Incluye los bloques índice. |
| Promedio de accesos | `total de accesos a bloques / operaciones de acceso`. Si no hubo operaciones, muestra `0.000` y lo indica. |

La fragmentación mide la dispersión del espacio libre. En la asignación contigua puede haber suficientes bloques libres en total y aun así fallar si ningún tramo alcanza. Los mecanismos enlazado e indexado pueden usar bloques libres separados.

El resumen final incluye el mecanismo, el motivo y el tiempo de finalización, el rango de tamaños, los bloques completos, libres y ocupados, la utilización, los archivos creados, eliminados y existentes, la fragmentación final y máxima, y los contadores y el promedio de acceso.

## 6. Finalización y errores

La simulación termina cuando un intento de creación falla. El motivo indica si faltan bloques libres, si el espacio está fragmentado para la asignación contigua o si se alcanzó un límite del mecanismo, como la capacidad de un bloque índice.

Si falla una reserva de memoria al asignar o registrar un archivo, se muestra el motivo y el resumen conserva el último estado válido. Las entradas inválidas se rechazan antes de iniciar los eventos. El programa devuelve código **1** tanto ante una entrada inválida como al terminar por una asignación fallida.

## 7. Arquitectura y archivos

El simulador procesa los eventos en un solo hilo. Usa un reloj monotónico y plazos independientes para mantener las frecuencias de creación, eliminación y acceso.

| Archivo | Responsabilidad |
|---|---|
| `src/main.cpp` | Lectura, validación, planificación de eventos y salida. |
| `src/disco.h`, `src/disco.cpp` | Representación del disco y de los archivos, conteo de bloques y eliminación. |
| `src/asignacion.h`, `src/asignacion.cpp` | Asignación contigua, enlazada e indexada. |
| `src/asignacion_contigua.h` | Variante de First-Fit sobre el vector de bloques, cubierta por las pruebas de asignación contigua. |
| `src/acceso.h`, `src/acceso.cpp` | Traducción de posiciones lógicas y cálculo del costo de acceso. |
| `src/estadisticas.h`, `src/estadisticas.cpp` | Mayor tramo libre, fragmentación, utilización y promedio de accesos. |
| `Makefile` | Compilación del simulador y ejecución de pruebas. |
| `tests/` | Pruebas C++ y de integración. |

## 8. Pruebas

```bash
make test
make -B -j4 test
```

El segundo comando fuerza la recompilación con hasta cuatro trabajos en paralelo. Para ejecutar un grupo individual:

```bash
make test-estadisticas
```

Las pruebas C++ cubren disco, los tres mecanismos, eliminación y reutilización, acceso lógico y estadísticas. `tests/simulador.py` comprueba entradas, eventos en tiempo real y la consistencia del resumen. El ejecutable de prueba construido con `tests/simulador_memoria.cpp` simula un fallo de memoria para comprobar el cierre.

## 9. Limitaciones y alcance

- El disco y sus archivos se simulan en memoria. El tamaño máximo depende de la memoria disponible y de la cantidad de bloques.
- Las pruebas de integración esperan los intervalos reales. Los tiempos impresos pueden variar ligeramente por la planificación del sistema operativo.
- El mecanismo indexado usa un solo bloque índice por archivo. Los enlaces y las referencias tienen un ancho de 32 bits.
- Solo se contabilizan bloques completos. Si sobra espacio al dividir el disco en bloques, ese resto queda fuera de la simulación.

## Video de funcionamiento

[Video demostrativo de la Tarea 3](https://drive.google.com/drive/u/1/folders/1uBWWCyPvhCa8zrtRWtWCeKNvuEj87X23)

## Autores

- Juan Pablo Manríquez
- Cristóbal Deck
