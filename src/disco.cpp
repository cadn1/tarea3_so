#include "disco.h"

#include <algorithm>

void inicializarBloques(Disco& disco, std::vector<int>::size_type totalBloques) {
    disco.bloques.assign(totalBloques, bloqueLibre);
    disco.archivos.clear();
}

std::vector<int>::size_type contarBloquesLibres(const std::vector<int>& bloques) {
    return std::count(bloques.cbegin(), bloques.cend(), bloqueLibre);
}

bool eliminarArchivo(Disco& disco, int identificador) {
    const auto archivo = std::find_if(disco.archivos.begin(), disco.archivos.end(),
                                     [identificador](const Archivo& existente) {
                                         return existente.identificador == identificador;
                                     });
    if (archivo == disco.archivos.end()) {
        return false;
    }

    // La lista incluye el bloque índice. Los enlaces y las referencias viven en Archivo.
    for (const auto posicion : archivo->bloques) {
        disco.bloques[posicion] = bloqueLibre;
    }
    disco.archivos.erase(archivo);
    return true;
}
