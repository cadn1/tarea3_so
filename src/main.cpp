#include "asignacion.h"

#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <sstream>
#include <string>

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

int main() {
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
    const long long tamanoGeneradoKb = distribucion(generador);

    int codigoSalida = 0;
    if (mecanismo == "contigua") {
        constexpr int idArchivo = 1;
        const auto resultado = asignarContigua(disco, idArchivo, tamanoGeneradoKb, bloqueKb);
        const auto bloquesNecesarios = calcularBloquesNecesarios(tamanoGeneradoKb, bloqueKb);

        if (resultado == ResultadoAsignacion::espacioInsuficiente) {
            std::cerr << "[!] ERROR: ESPACIO CONTIGUO INSUFICIENTE. SE REQUIEREN "
                      << bloquesNecesarios << " BLOQUES [!].\n";
            codigoSalida = 1;
        } else if (resultado == ResultadoAsignacion::fragmentacionExterna) {
            std::cerr << "[!] ERROR: FRAGMENTACIÓN EXTERNA. NO HAY UN TRAMO LIBRE DE "
                      << bloquesNecesarios << " BLOQUES CONSECUTIVOS [!].\n";
            codigoSalida = 1;
        } else if (resultado != ResultadoAsignacion::exitosa) {
            std::cerr << "[!] ERROR: NO SE PUDO ASIGNAR EL ARCHIVO [!].\n";
            codigoSalida = 1;
        } else {
            const auto& bloquesArchivo = disco.archivos.back().bloques;
            const auto bloqueInicial = bloquesArchivo.front();
            const auto bloqueFinal = bloquesArchivo.back();
            std::cout << "ID DEL ARCHIVO: " << idArchivo << '\n'
                      << "TAMAÑO DEL ARCHIVO: " << tamanoGeneradoKb << " KB\n"
                      << "BLOQUE INICIAL: " << bloqueInicial << '\n'
                      << "BLOQUE FINAL: " << bloqueFinal << '\n'
                      << "BLOQUES ASIGNADOS: " << bloquesNecesarios << '\n';
        }
    }

    const auto libres = contarBloquesLibres(bloques);
    const auto ocupados = bloques.size() - libres;

    std::cout << "MECANISMO ELEGIDO: " << mecanismo << '\n';
    std::cout << "RANGO DE TAMAÑOS DE ARCHIVO: " << archivoMinKb << " a " << archivoMaxKb << " KB\n";
    std::cout << "BLOQUES COMPLETOS: " << totalBloques << '\n';
    std::cout << "BLOQUES LIBRES: " << libres << '\n';
    std::cout << "BLOQUES OCUPADOS: " << ocupados << '\n';
    std::cout << "TAMAÑO GENERADO: " << tamanoGeneradoKb << " KB\n";
    return codigoSalida;
}
