#include "disco.h"

#include <algorithm>

void inicializarBloques(Disco& disco, std::vector<int>::size_type totalBloques) {
    disco.bloques.assign(totalBloques, bloqueLibre);
    disco.archivos.clear();
}

std::vector<int>::size_type contarBloquesLibres(const std::vector<int>& bloques) {
    return std::count(bloques.cbegin(), bloques.cend(), bloqueLibre);
}
