#ifndef DISCO_H
#define DISCO_H

#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>
#include <vector>

inline constexpr long long kbPorMb = 1024;
inline constexpr int bytesPorKb = 1024;
inline constexpr int bytesPorPuntero = 4;
inline constexpr int bloqueLibre = -1;
using EnlaceBloque = std::uint32_t;
inline constexpr EnlaceBloque finCadena = std::numeric_limits<EnlaceBloque>::max();

struct BloqueIndice {
    std::vector<int>::size_type posicion;
    // Cada entrada de cuatro bytes apunta al bloque de datos en esa posición lógica.
    std::vector<std::uint32_t> referencias;
};

struct Archivo {
    int identificador;
    long long tamanoKb;
    // Posiciones de los bloques asociados en el vector del disco.
    std::vector<std::vector<int>::size_type> bloques;
    EnlaceBloque bloqueInicial = finCadena;
    // Índice físico del bloque -> índice físico del siguiente, o finCadena.
    std::unordered_map<EnlaceBloque, EnlaceBloque> enlaces{};
    std::optional<BloqueIndice> indice{};
};

struct Disco {
    // Cada posición contiene bloqueLibre o el identificador del archivo propietario.
    std::vector<int> bloques;
    std::vector<Archivo> archivos;
};

void inicializarBloques(Disco& disco, std::vector<int>::size_type totalBloques);
std::vector<int>::size_type contarBloquesLibres(const std::vector<int>& bloques);
bool eliminarArchivo(Disco& disco, int identificador);

#endif
