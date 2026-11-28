#include "asignacion_contigua.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <sstream>
#include <string>
#include <vector>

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
    constexpr long long kbPorMb = 1024;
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
    std::vector<int> bloques;

    if (static_cast<unsigned long long>(totalBloques) > bloques.max_size()) {
        std::cerr << "[!] ERROR: HAY DEMASIADOS BLOQUES PARA EL VECTOR [!].\n";
        return 1;
    }

    std::cout << "MECANISMO DE ASIGNACIÓN (contigua, enlazada o indexada):" << std::endl;
    std::string mecanismo;
    if (!std::getline(std::cin, mecanismo) ||
        (mecanismo != "contigua" && mecanismo != "enlazada" && mecanismo != "indexada")) {
        std::cerr << "[!] ERROR: ESCRIBE contigua, enlazada o indexada [!].\n";
        return 1;
    }

    long long minimoKb;
    long long maximoKb;
    if (!leerEnteroPositivo("TAMAÑO MÍNIMO DE ARCHIVO (KB):", minimoKb) ||
        !leerEnteroPositivo("TAMAÑO MÁXIMO DE ARCHIVO (KB):", maximoKb)) {
        std::cerr << "[!] ERROR: INGRESA UN ENTERO POSITIVO [!].\n";
        return 1;
    }

    if (minimoKb > maximoKb) {
        std::cerr << "[!] ERROR: EL TAMAÑO MÍNIMO DE ARCHIVO SUPERA AL MÁXIMO [!].\n";
        return 1;
    }

    try {
        bloques.resize(static_cast<std::vector<int>::size_type>(totalBloques), bloqueLibre);
    } catch (const std::bad_alloc&) {
        std::cerr << "[!] ERROR: NO HAY MEMORIA SUFICIENTE PARA LOS BLOQUES [!].\n";
        return 1;
    }

    std::random_device semilla;
    std::mt19937 generador(semilla());
    std::uniform_int_distribution<long long> distribucion(minimoKb, maximoKb);
    const long long tamanoGeneradoKb = distribucion(generador);

    int codigoSalida = 0;
    if (mecanismo == "contigua") {
        constexpr int idArchivo = 1;
        const long long bloquesNecesarios =
            tamanoGeneradoKb / bloqueKb + (tamanoGeneradoKb % bloqueKb != 0);
        const auto resultado = asignarContigua(bloques, bloquesNecesarios, idArchivo);

        if (resultado.estado == EstadoAsignacionContigua::espacioInsuficiente) {
            std::cerr << "[!] ERROR: ESPACIO CONTIGUO INSUFICIENTE. SE REQUIEREN "
                      << bloquesNecesarios << " BLOQUES [!].\n";
            codigoSalida = 1;
        } else if (resultado.estado == EstadoAsignacionContigua::fragmentacionExterna) {
            std::cerr << "[!] ERROR: FRAGMENTACIÓN EXTERNA. NO HAY UN TRAMO LIBRE DE "
                      << bloquesNecesarios << " BLOQUES CONSECUTIVOS [!].\n";
            codigoSalida = 1;
        } else {
            const long long bloqueInicial = resultado.bloqueInicial;
            const long long bloqueFinal = bloqueInicial + (bloquesNecesarios - 1);
            std::cout << "ID DEL ARCHIVO: " << idArchivo << '\n'
                      << "TAMAÑO DEL ARCHIVO: " << tamanoGeneradoKb << " KB\n"
                      << "BLOQUE INICIAL: " << bloqueInicial << '\n'
                      << "BLOQUE FINAL: " << bloqueFinal << '\n'
                      << "BLOQUES ASIGNADOS: " << bloquesNecesarios << '\n';
        }
    }

    const auto libres = std::count(bloques.cbegin(), bloques.cend(), bloqueLibre);
    const auto ocupados = std::count_if(bloques.cbegin(), bloques.cend(),
                                       [](int bloque) { return bloque > 0; });

    std::cout << "MECANISMO ELEGIDO: " << mecanismo << '\n';
    std::cout << "RANGO DE TAMAÑOS DE ARCHIVO: " << minimoKb << " a " << maximoKb << " KB\n";
    std::cout << "BLOQUES COMPLETOS: " << totalBloques << '\n';
    std::cout << "BLOQUES LIBRES: " << libres << '\n';
    std::cout << "BLOQUES OCUPADOS: " << ocupados << '\n';
    std::cout << "TAMAÑO GENERADO: " << tamanoGeneradoKb << " KB\n";
    return codigoSalida;
}
