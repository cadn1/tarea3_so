#include "comprobaciones.h"

#include <iostream>
#include <limits>

int main() {
    using Resultado = ResultadoAsignacion;
    const auto maximo = std::numeric_limits<long long>::max();
    assert(calcularBloquesNecesarios(16, 8) == 2);
    assert(calcularBloquesNecesarios(17, 8) == 3);
    assert(calcularBloquesNecesarios(maximo, 1) == maximo);
    assert(calcularBloquesNecesarios(maximo, 2) == maximo / 2 + 1);
    assert(calcularBloquesNecesarios(1, 0) == 0);

    Disco disco;
    inicializarBloques(disco, 5);
    assert(asignarContigua(disco, 1, 40, 8) == Resultado::exitosa);
    assert((disco.bloques == std::vector<int>{1, 1, 1, 1, 1}));

    // El primer hueco es pequeño y hay dos tramos posteriores que sirven.
    disco = {{-1, 1, -1, -1, 1, -1, -1}, {{1, 16, {1, 4}}}};
    assert(asignarContigua(disco, 2, 16, 8) == Resultado::exitosa);
    assert((disco.bloques == std::vector<int>{-1, 1, 2, 2, 1, -1, -1}));
    assert((disco.archivos.back().bloques == std::vector<std::size_t>{2, 3}));

    disco = {{1, -1, 2, -1, 2}, {{1, 8, {0}}, {2, 16, {2, 4}}}};
    comprobarFallo(asignarContigua, disco, 3, 16, 8, Resultado::fragmentacionExterna);

    disco = {{-1, -1, 7, -1, -1, -1}, {{7, 1, {2}}}};
    assert(asignarContigua(disco, 1, 3, 1) == Resultado::exitosa);
    assert((disco.archivos.back().bloques == std::vector<std::size_t>{3, 4, 5}));
    assert((disco.bloques == std::vector<int>{-1, -1, 7, 1, 1, 1}));
    std::cout << "Asignación desde el índice 3: [-1, -1, 7, 1, 1, 1].\n";

    disco = {{-1, -1, 7, -1, -1, 8}, {{7, 1, {2}}, {8, 1, {5}}}};
    comprobarFallo(asignarContigua, disco, 1, 3, 1, Resultado::fragmentacionExterna);
    std::cout << "Fragmentación externa: disco intacto.\n";
    comprobarFallo(asignarContigua, disco, 1, 5, 1, Resultado::espacioInsuficiente);
    std::cout << "Espacio insuficiente: disco intacto.\n";
}
