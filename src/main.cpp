#include "acceso.h"
#include "asignacion.h"
#include "estadisticas.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <sstream>
#include <string>
#include <thread>

bool leerEnteroPositivo(const char* mensaje, long long& valor) {
    std::cout << mensaje << std::endl;

    std::string linea; // LEER HASTA ENTER
    if (!std::getline(std::cin, linea)) {
        return false;
    }

    std::istringstream entrada(linea); // VERIFICAR QUE SEA ENTERO POSITIVO (3 CONDICIONES)
    char sobrante;
    return (entrada >> valor) && valor > 0 && !(entrada >> sobrante);
}

std::string mostrarBytes(PosicionBytes valor) {
    std::string texto;
    do {
        texto.push_back(static_cast<char>('0' + valor % 10));
        valor /= 10;
    } while (valor > 0);
    std::reverse(texto.begin(), texto.end());
    return texto;
}

void mostrarFragmentacion(const EstadisticasDisco& estadisticas, bool contigua) {
    std::cout << std::fixed << std::setprecision(3)
              << "FRAGMENTACIÓN EXTERNA ACTUAL: " << estadisticas.fragmentacionExterna << " %\n"
              << "MAYOR TRAMO LIBRE: " << estadisticas.mayorTramoLibre << " BLOQUES\n";
    if (contigua) {
        std::cout << "ASIGNACIÓN CONTIGUA: EL ARCHIVO DEBE CABER EN UN SOLO TRAMO LIBRE.\n";
    } else {
        std::cout << "DISPERSIÓN DEL ESPACIO LIBRE: EL MECANISMO ADMITE BLOQUES NO CONSECUTIVOS.\n";
    }
}

void mostrarEncabezado(const char* titulo) {
    std::cout << "\n=== " << titulo << " ===\n\n";
}

int main() {
    mostrarEncabezado("PARÁMETROS");
    long long discoMb;
    long long bloqueKb;

    if (!leerEnteroPositivo("TAMAÑO DEL DISCO (MB):", discoMb) ||
        !leerEnteroPositivo("TAMAÑO DEL BLOQUE (KB):", bloqueKb)) {
        std::cerr << "[!] ERROR: INGRESA UN ENTERO POSITIVO [!].\n";
        return 1;
    }

    if (discoMb > std::numeric_limits<long long>::max() / kbPorMb) {
        std::cerr << "[!] ERROR: EL TAMAÑO DEL DISCO ES DEMASIADO GRANDE [!].\n";
        return 1;
    }

    const long long discoKb = discoMb * kbPorMb;
    const long long totalBloques = discoKb / bloqueKb;
    if (totalBloques == 0) {
        std::cerr << "[!] ERROR: EL DISCO NO TIENE BLOQUES COMPLETOS [!].\n";
        return 1;
    }

    Disco disco;
    auto& bloques = disco.bloques;

    if (static_cast<unsigned long long>(totalBloques) > bloques.max_size()) {
        std::cerr << "[!] ERROR: HAY DEMASIADOS BLOQUES PARA EL VECTOR [!].\n";
        return 1;
    }

    long long archivoMinKb;
    long long archivoMaxKb;
    if (!leerEnteroPositivo("TAMAÑO MÍNIMO DE ARCHIVO (KB):", archivoMinKb) ||
        !leerEnteroPositivo("TAMAÑO MÁXIMO DE ARCHIVO (KB):", archivoMaxKb)) {
        std::cerr << "[!] ERROR: INGRESA UN ENTERO POSITIVO [!].\n";
        return 1;
    }

    if (archivoMinKb > archivoMaxKb) {
        std::cerr << "[!] ERROR: EL TAMAÑO MÍNIMO SUPERA AL MÁXIMO [!].\n";
        return 1;
    }

    std::cout << "MECANISMO DE ASIGNACIÓN (contigua, enlazada o indexada):" << std::endl;
    std::string mecanismo;
    if (!std::getline(std::cin, mecanismo) ||
        (mecanismo != "contigua" && mecanismo != "enlazada" && mecanismo != "indexada")) {
        std::cerr << "[!] ERROR: ESCRIBE contigua, enlazada o indexada [!].\n";
        return 1;
    }

    try {
        inicializarBloques(disco, static_cast<std::vector<int>::size_type>(totalBloques));
    } catch (const std::bad_alloc&) {
        std::cerr << "[!] ERROR: NO HAY MEMORIA SUFICIENTE PARA LOS BLOQUES [!].\n";
        return 1;
    }

    std::random_device semilla;
    std::mt19937 generador(semilla());
    std::uniform_int_distribution<long long> distribucion(archivoMinKb, archivoMaxKb);
    const bool enlazada = mecanismo == "enlazada";
    const bool indexada = mecanismo == "indexada";
    auto asignar = asignarContigua;
    if (enlazada) {
        asignar = asignarEnlazada;
    } else if (indexada) {
        asignar = asignarIndexada;
    }

    using Reloj = std::chrono::steady_clock;
    constexpr std::chrono::seconds intervaloCreacion{2};
    constexpr std::chrono::seconds inicioEliminacion{30};
    constexpr std::chrono::seconds intervaloEliminacion{5};
    constexpr std::chrono::seconds inicioAcceso{30};
    constexpr std::chrono::seconds intervaloAcceso{5};
    mostrarEncabezado("INICIO DE LA SIMULACIÓN");
    std::cout << std::flush;
    const auto inicio = Reloj::now();
    auto proximaCreacion = inicio + intervaloCreacion;
    auto proximaEliminacion = inicio + inicioEliminacion;
    auto proximoAcceso = inicio + inicioAcceso;
    unsigned int siguienteId = 1;
    unsigned int archivosCreados = 0;
    unsigned int archivosEliminados = 0;
    std::uint64_t operacionesAcceso = 0;
    std::uint64_t accesosBloques = 0;
    auto estadisticas = medirDisco(bloques);
    double fragmentacionMaxima = estadisticas.fragmentacionExterna;
    const char* motivoFinal = "IDENTIFICADORES DE ARCHIVO AGOTADOS";
    for (;;) {
        // En un empate se procesa eliminación, acceso y creación, en ese orden.
        if (proximaEliminacion <= proximaCreacion && proximaEliminacion <= proximoAcceso) {
            std::this_thread::sleep_until(proximaEliminacion);
            proximaEliminacion += intervaloEliminacion;
            if (disco.archivos.empty()) {
                continue;
            }

            std::uniform_int_distribution<std::size_t> elegirArchivo(0, disco.archivos.size() - 1);
            const int idEliminado = disco.archivos[elegirArchivo(generador)].identificador;
            if (eliminarArchivo(disco, idEliminado)) {
                ++archivosEliminados;
                const std::chrono::duration<double> transcurrido = Reloj::now() - inicio;
                mostrarEncabezado("ELIMINACIÓN");
                std::cout << std::fixed << std::setprecision(3)
                          << "TIEMPO DE ELIMINACIÓN: " << transcurrido.count() << " s\n"
                          << "ID DEL ARCHIVO ELIMINADO: " << idEliminado << '\n';
                estadisticas = medirDisco(bloques);
                fragmentacionMaxima = std::max(fragmentacionMaxima, estadisticas.fragmentacionExterna);
                mostrarFragmentacion(estadisticas, !enlazada && !indexada);
                std::cout << std::flush;
            }
            continue;
        }

        if (proximoAcceso <= proximaCreacion) {
            std::this_thread::sleep_until(proximoAcceso);
            proximoAcceso += intervaloAcceso;
            if (disco.archivos.empty()) {
                continue;
            }

            std::uniform_int_distribution<std::size_t> elegirArchivo(0, disco.archivos.size() - 1);
            const auto& archivo = disco.archivos[elegirArchivo(generador)];
            // Cada KB tiene la misma cantidad de bytes, incluso para archivos muy grandes.
            std::uniform_int_distribution<long long> elegirKb(0, archivo.tamanoKb - 1);
            std::uniform_int_distribution<int> elegirByte(0, bytesPorKb - 1);
            const auto posicion = static_cast<PosicionBytes>(elegirKb(generador)) * bytesPorKb
                                + elegirByte(generador);
            const auto acceso = accederArchivo(archivo, posicion, bloqueKb);
            if (acceso) {
                ++operacionesAcceso;
                accesosBloques += acceso->accesos;
                const std::chrono::duration<double> transcurrido = Reloj::now() - inicio;
                mostrarEncabezado("ACCESO");
                std::cout << std::fixed << std::setprecision(3)
                          << "TIEMPO DE ACCESO: " << transcurrido.count() << " s\n"
                          << "ID DEL ARCHIVO ACCEDIDO: " << archivo.identificador << '\n'
                          << "POSICIÓN LÓGICA: " << mostrarBytes(posicion) << " bytes\n"
                          << "BLOQUE LÓGICO: " << acceso->bloqueLogico << '\n'
                          << "DESPLAZAMIENTO: " << mostrarBytes(acceso->desplazamiento) << " bytes\n"
                          << "BLOQUE FÍSICO: " << acceso->bloqueFisico << '\n'
                          << "ACCESOS A BLOQUES: " << acceso->accesos << std::endl;
            }
            continue;
        }

        std::this_thread::sleep_until(proximaCreacion);
        proximaCreacion += intervaloCreacion;
        const std::chrono::duration<double> transcurrido = Reloj::now() - inicio;
        mostrarEncabezado("CREACIÓN");
        std::cout << std::fixed << std::setprecision(3)
                  << "TIEMPO TRANSCURRIDO: " << transcurrido.count() << " s\n";

        if (siguienteId > static_cast<unsigned int>(std::numeric_limits<int>::max())) {
            std::cerr << "[!] ERROR: SE AGOTARON LOS IDENTIFICADORES DE ARCHIVO [!].\n";
            break;
        }
        const int idArchivo = static_cast<int>(siguienteId);
        const long long tamanoGeneradoKb = distribucion(generador);
        ResultadoAsignacion resultado;
        try {
            resultado = asignar(disco, idArchivo, tamanoGeneradoKb, bloqueKb);
        } catch (const std::bad_alloc&) {
            motivoFinal = "MEMORIA INSUFICIENTE PARA ASIGNAR O REGISTRAR EL ARCHIVO";
            std::cerr << "[!] ERROR: " << motivoFinal << " [!].\n";
            break;
        }

        if (resultado == ResultadoAsignacion::espacioInsuficiente) {
            motivoFinal = "ESPACIO INSUFICIENTE";
            if (enlazada) {
                std::cerr << "[!] ERROR: ESPACIO INSUFICIENTE PARA LA CADENA [!].\n";
            } else if (indexada) {
                std::cerr << "[!] ERROR: ESPACIO INSUFICIENTE PARA EL ÍNDICE Y LOS DATOS [!].\n";
            } else {
                std::cerr << "[!] ERROR: ESPACIO CONTIGUO INSUFICIENTE. SE REQUIEREN "
                          << calcularBloquesNecesarios(tamanoGeneradoKb, bloqueKb) << " BLOQUES [!].\n";
            }
            break;
        } else if (resultado == ResultadoAsignacion::capacidadIndiceExcedida) {
            motivoFinal = "LÍMITE DEL MECANISMO: CAPACIDAD DEL BLOQUE ÍNDICE";
            std::cerr << "[!] ERROR: EL ARCHIVO SUPERA LA CAPACIDAD DE UN BLOQUE ÍNDICE [!].\n";
            break;
        } else if (resultado == ResultadoAsignacion::limiteDeReferencias) {
            motivoFinal = "LÍMITE DEL MECANISMO: BLOQUES NO REFERENCIABLES";
            std::cerr << "[!] ERROR: NO HAY SUFICIENTES BLOQUES LIBRES REFERENCIABLES [!].\n";
            break;
        } else if (resultado == ResultadoAsignacion::fragmentacionExterna) {
            motivoFinal = "FRAGMENTACIÓN EXTERNA: ESPACIO LIBRE SUFICIENTE, TRAMO CONTIGUO INSUFICIENTE";
            std::cerr << "[!] ERROR: FRAGMENTACIÓN EXTERNA. NO HAY UN TRAMO LIBRE DE "
                      << calcularBloquesNecesarios(tamanoGeneradoKb, bloqueKb) << " BLOQUES CONSECUTIVOS [!].\n";
            break;
        } else if (resultado == ResultadoAsignacion::identificadorInvalido) {
            motivoFinal = "IDENTIFICADOR DE ARCHIVO INVÁLIDO";
            std::cerr << "[!] ERROR: IDENTIFICADOR DE ARCHIVO INVÁLIDO [!].\n";
            break;
        } else if (resultado == ResultadoAsignacion::archivoDuplicado) {
            motivoFinal = "IDENTIFICADOR DE ARCHIVO DUPLICADO";
            std::cerr << "[!] ERROR: IDENTIFICADOR DE ARCHIVO DUPLICADO [!].\n";
            break;
        } else if (resultado == ResultadoAsignacion::tamanoInvalido) {
            motivoFinal = "TAMAÑO DE ARCHIVO O BLOQUE INVÁLIDO";
            std::cerr << "[!] ERROR: TAMAÑO DE ARCHIVO O BLOQUE INVÁLIDO [!].\n";
            break;
        }

        ++siguienteId;
        ++archivosCreados;
        const auto& archivo = disco.archivos.back();
        std::cout << "ID DEL ARCHIVO: " << idArchivo << '\n'
                  << "TAMAÑO DEL ARCHIVO: " << tamanoGeneradoKb << " KB\n";
        if (enlazada) {
            std::cout << "BLOQUE INICIAL: " << archivo.bloqueInicial << '\n'
                      << "CADENA ASIGNADA: ";
            for (auto bloque = archivo.bloqueInicial; bloque != finCadena;
                 bloque = archivo.enlaces.at(bloque)) {
                std::cout << bloque << " → ";
            }
            std::cout << "FIN\n";
        } else if (indexada) {
            const auto& indice = *archivo.indice;
            std::cout << "BLOQUE ÍNDICE: " << indice.posicion << '\n'
                      << "BLOQUES DE DATOS: [";
            for (std::size_t entrada = 0; entrada < indice.referencias.size(); ++entrada) {
                if (entrada != 0) {
                    std::cout << ", ";
                }
                std::cout << indice.referencias[entrada];
            }
            std::cout << "]\n";
        } else {
            std::cout << "BLOQUE INICIAL: " << archivo.bloques.front() << '\n'
                      << "BLOQUE FINAL: " << archivo.bloques.back() << '\n';
        }
        std::cout << "BLOQUES ASIGNADOS: " << archivo.bloques.size() << '\n';
        estadisticas = medirDisco(bloques);
        fragmentacionMaxima = std::max(fragmentacionMaxima, estadisticas.fragmentacionExterna);
        mostrarFragmentacion(estadisticas, !enlazada && !indexada);
        std::cout << std::flush;
    }

    const std::chrono::duration<double> tiempoTotal = Reloj::now() - inicio;
    mostrarEncabezado("RESUMEN FINAL DE LA SIMULACIÓN");
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "MOTIVO DE FINALIZACIÓN: " << motivoFinal << '\n';
    std::cout << "MECANISMO ELEGIDO: " << mecanismo << '\n';
    std::cout << "TIEMPO TOTAL DE SIMULACIÓN: " << tiempoTotal.count() << " s\n";
    std::cout << "\n--- ARCHIVOS ---\n";
    std::cout << "RANGO DE TAMAÑOS DE ARCHIVO: " << archivoMinKb << " a " << archivoMaxKb << " KB\n";
    std::cout << "ARCHIVOS CREADOS: " << archivosCreados << '\n';
    std::cout << "ARCHIVOS ELIMINADOS: " << archivosEliminados << '\n';
    std::cout << "ARCHIVOS EXISTENTES: " << disco.archivos.size() << '\n';
    std::cout << "\n--- UTILIZACIÓN DEL DISCO ---\n";
    std::cout << "BLOQUES COMPLETOS: " << totalBloques << '\n';
    std::cout << "BLOQUES LIBRES: " << estadisticas.libres << '\n';
    std::cout << "BLOQUES OCUPADOS: " << estadisticas.ocupados << '\n';
    std::cout << "UTILIZACIÓN DEL DISCO: " << estadisticas.utilizacion << " %\n";
    std::cout << "\n--- FRAGMENTACIÓN EXTERNA ---\n";
    std::cout << "FRAGMENTACIÓN EXTERNA FINAL: " << estadisticas.fragmentacionExterna << " %\n";
    std::cout << "FRAGMENTACIÓN EXTERNA MÁXIMA: " << fragmentacionMaxima << " %\n";
    std::cout << "\n--- ACCESOS ---\n";
    std::cout << "OPERACIONES DE ACCESO: " << operacionesAcceso << '\n';
    std::cout << "TOTAL DE ACCESOS A BLOQUES: " << accesosBloques << '\n';
    std::cout << "PROMEDIO DE ACCESOS A BLOQUES POR OPERACIÓN: "
              << calcularPromedioAccesos(accesosBloques, operacionesAcceso) << '\n';
    if (operacionesAcceso == 0) {
        std::cout << "NO HUBO ACCESOS A ARCHIVOS.\n";
    }
    return 1;
}
