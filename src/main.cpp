#include <algorithm>
#include <iostream>
#include <limits>
#include <new>
#include <sstream>
#include <string>
#include <vector>

constexpr int bloqueLibre = -1;

struct Archivo {
    int identificador;
    long long tamanoKb;
    // Posiciones de los bloques asociados en el vector del disco.
    std::vector<std::vector<int>::size_type> bloques;
};

struct Disco {
    // Cada posición contiene bloqueLibre o el identificador del archivo propietario.
    std::vector<int> bloques;
    std::vector<Archivo> archivos;
};

std::vector<int>::size_type contarBloquesLibres(const std::vector<int>& bloques) {
    return std::count(bloques.cbegin(), bloques.cend(), bloqueLibre);
}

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
        bloques.resize(static_cast<std::vector<int>::size_type>(totalBloques), bloqueLibre);
    } catch (const std::bad_alloc&) {
        std::cerr << "[!] ERROR: NO HAY MEMORIA SUFICIENTE PARA LOS BLOQUES [!].\n";
        return 1;
    }

    const auto libres = contarBloquesLibres(bloques);
    const auto ocupados = bloques.size() - libres;

    std::cout << "MECANISMO ELEGIDO: " << mecanismo << '\n';
    std::cout << "BLOQUES COMPLETOS: " << totalBloques << '\n';
    std::cout << "BLOQUES LIBRES: " << libres << '\n';
    std::cout << "BLOQUES OCUPADOS: " << ocupados << '\n';
    return 0;
}
