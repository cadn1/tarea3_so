#include "comprobaciones.h"

#include <initializer_list>
#include <limits>

void comprobarCadena(const Archivo& archivo, std::initializer_list<EnlaceBloque> esperada) {
    assert(archivo.enlaces.size() == esperada.size());
    auto bloque = archivo.bloqueInicial;
    for (const auto indice : esperada) {
        assert(bloque == indice);
        bloque = archivo.enlaces.at(bloque);
    }
    assert(bloque == finCadena);
}

int main() {
    using Resultado = ResultadoAsignacion;
    Disco disco;
    inicializarBloques(disco, kbPorMb / 4);
    assert(asignarEnlazada(disco, 1, 4, 4) == Resultado::exitosa);
    assert(disco.archivos.size() == 1);
    comprobarCadena(disco.archivos.back(), {0, 1});
    assert(disco.bloques[0] == 1 && disco.bloques[1] == 1);
    assert(contarBloquesLibres(disco.bloques) == 254);
    assert(disco.bloques.size() - contarBloquesLibres(disco.bloques) == 2);

    inicializarBloques(disco, kbPorMb / 4);
    assert(asignarContigua(disco, 1, 4, 4) == Resultado::exitosa);
    assert((disco.archivos.back().bloques == std::vector<std::vector<int>::size_type>{0}));
    assert(contarBloquesLibres(disco.bloques) == 255);

    const Archivo archivo7{7, 1, {1}, 1, {{1, finCadena}}};
    const Archivo archivo8{8, 1, {3}};
    disco = {{bloqueLibre, 7, bloqueLibre, 8, bloqueLibre}, {archivo7, archivo8}};
    assert(asignarEnlazada(disco, 1, 2, 1) == Resultado::exitosa);
    comprobarCadena(disco.archivos.back(), {0, 2, 4});
    assert((disco.bloques == std::vector<int>{1, 7, 1, 8, 1}));
    comprobarCadena(disco.archivos.front(), {1});

    disco = {{bloqueLibre, 7, bloqueLibre, 8}, {archivo7, archivo8}};
    comprobarFallo(asignarEnlazada, disco, 1, 2, 1, Resultado::espacioInsuficiente);
    comprobarFallo(asignarEnlazada, disco, 7, 1, 1, Resultado::archivoDuplicado);
    comprobarFallo(asignarEnlazada, disco, 0, 1, 1, Resultado::identificadorInvalido);
    comprobarFallo(asignarEnlazada, disco, 1, 0, 1, Resultado::tamanoInvalido);
    comprobarFallo(asignarEnlazada, disco, 1, 1, 0, Resultado::tamanoInvalido);
    const auto maximo = std::numeric_limits<long long>::max();
    comprobarFallo(asignarEnlazada, disco, 1, maximo, 1, Resultado::espacioInsuficiente);
    assert(asignarEnlazada(disco, 1, maximo, maximo) == Resultado::exitosa);
    comprobarCadena(disco.archivos.back(), {0, 2});
}
