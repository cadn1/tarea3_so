#ifndef DISCO_H
#define DISCO_H

#include <vector>

inline constexpr long long kbPorMb = 1024;
inline constexpr int bloqueLibre = -1;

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

void inicializarBloques(Disco& disco, std::vector<int>::size_type totalBloques);
std::vector<int>::size_type contarBloquesLibres(const std::vector<int>& bloques);

#endif
