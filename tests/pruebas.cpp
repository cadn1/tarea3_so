#include "asignacion.h"

#include <cassert>
#include <limits>

void comprobarFallo(Disco& disco, int identificador, long long tamanoKb,
                    long long bloqueKb, ResultadoAsignacion esperado) {
    const Disco anterior = disco;
    assert(asignarContigua(disco, identificador, tamanoKb, bloqueKb) == esperado);
    assert(disco.bloques == anterior.bloques);
    assert(disco.archivos.size() == anterior.archivos.size());
    for (std::vector<Archivo>::size_type indice = 0; indice < disco.archivos.size(); ++indice) {
        const auto& actual = disco.archivos[indice];
        const auto& previo = anterior.archivos[indice];
        assert(actual.identificador == previo.identificador);
        assert(actual.tamanoKb == previo.tamanoKb);
        assert(actual.bloques == previo.bloques);
    }
}

int main() {
    using Resultado = ResultadoAsignacion;

    const auto maximo = std::numeric_limits<long long>::max();
    assert(calcularBloquesNecesarios(16, 8) == 2);
    assert(calcularBloquesNecesarios(17, 8) == 3);
    assert(calcularBloquesNecesarios(maximo, 1) == maximo);
    assert(calcularBloquesNecesarios(maximo, 2) == maximo / 2 + 1);
    assert(calcularBloquesNecesarios(1, 0) == 0);

    Disco disco;
    assert(disco.archivos.empty());
    assert(contarBloquesLibres(disco.bloques) == 0);
    comprobarFallo(disco, 1, 1, 8, Resultado::espacioInsuficiente);

    inicializarBloques(disco, 5);
    assert(contarBloquesLibres(disco.bloques) == 5);
    assert(asignarContigua(disco, 1, 16, 8) == Resultado::exitosa);
    assert(contarBloquesLibres(disco.bloques) == 3);
    assert(disco.archivos.size() == 1);
    assert(disco.archivos.front().identificador == 1);
    assert(disco.archivos.front().tamanoKb == 16);
    assert((disco.archivos.front().bloques == std::vector<std::vector<int>::size_type>{0, 1}));

    comprobarFallo(disco, 2, 25, 8, Resultado::espacioInsuficiente);
    comprobarFallo(disco, 1, 8, 8, Resultado::archivoDuplicado);
    comprobarFallo(disco, 0, 8, 8, Resultado::identificadorInvalido);
    comprobarFallo(disco, bloqueLibre, 8, 8, Resultado::identificadorInvalido);
    comprobarFallo(disco, 2, 0, 8, Resultado::tamanoInvalido);
    comprobarFallo(disco, 2, 8, -1, Resultado::tamanoInvalido);

    assert(asignarContigua(disco, 2, 17, 8) == Resultado::exitosa);
    assert(disco.archivos.size() == 2);
    assert((disco.archivos.back().bloques == std::vector<std::vector<int>::size_type>{2, 3, 4}));
    assert((disco.bloques == std::vector<int>{1, 1, 2, 2, 2}));
    assert(contarBloquesLibres(disco.bloques) == 0);
    comprobarFallo(disco, 3, 1, 8, Resultado::espacioInsuficiente);

    inicializarBloques(disco, 5);
    assert(disco.archivos.empty());
    assert(contarBloquesLibres(disco.bloques) == 5);
    assert(asignarContigua(disco, 1, 40, 8) == Resultado::exitosa);
    assert((disco.bloques == std::vector<int>{1, 1, 1, 1, 1}));

    // Dos tramos de un bloque libre, separados por archivos.
    disco = {{1, bloqueLibre, 2, bloqueLibre, 2}, {{1, 8, {0}}, {2, 16, {2, 4}}}};
    comprobarFallo(disco, 3, 16, 8, Resultado::fragmentacionExterna);

    // El primer hueco es pequeño y hay dos tramos posteriores que sirven.
    disco = {{bloqueLibre, 1, bloqueLibre, bloqueLibre, 1, bloqueLibre, bloqueLibre},
             {{1, 16, {1, 4}}}};
    assert(asignarContigua(disco, 2, 16, 8) == Resultado::exitosa);
    assert((disco.bloques == std::vector<int>{bloqueLibre, 1, 2, 2, 1, bloqueLibre, bloqueLibre}));
    assert((disco.archivos.back().bloques == std::vector<std::vector<int>::size_type>{2, 3}));
}
