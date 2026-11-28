#include "comprobaciones.h"

#include <limits>

void comprobarIndice(const Disco& disco, std::size_t posicion,
                     const std::vector<std::uint32_t>& referencias, std::size_t libres) {
    const auto& archivo = disco.archivos.back();
    assert(archivo.indice);
    assert(archivo.indice->posicion == posicion);
    assert(archivo.indice->referencias == referencias);
    assert(archivo.bloques.size() == referencias.size() + 1);
    assert(disco.bloques.at(posicion) == archivo.identificador);
    for (const auto referencia : referencias) {
        assert(disco.bloques.at(referencia) == archivo.identificador);
    }
    assert(contarBloquesLibres(disco.bloques) == libres);
}

int main() {
    using Resultado = ResultadoAsignacion;
    Disco disco;
    inicializarBloques(disco, kbPorMb / 4);
    assert(asignarIndexada(disco, 1, 4, 4) == Resultado::exitosa);
    comprobarIndice(disco, 0, {1}, 254);

    inicializarBloques(disco, kbPorMb / 4);
    assert(asignarIndexada(disco, 1, 5, 4) == Resultado::exitosa);
    comprobarIndice(disco, 0, {1, 2}, 253);

    const Archivo archivo7{7, 1, {1}, 1, {{1, finCadena}}};
    const Archivo archivo8{8, 1, {3}};
    disco = {{bloqueLibre, 7, bloqueLibre, 8, bloqueLibre}, {archivo7, archivo8}};
    assert(asignarIndexada(disco, 1, 2, 1) == Resultado::exitosa);
    comprobarIndice(disco, 0, {2, 4}, 0);
    assert((disco.bloques == std::vector<int>{1, 7, 1, 8, 1}));

    const Archivo archivo8Indexado{8, 1, {3, 4}, finCadena, {}, BloqueIndice{3, {4}}};
    disco = {{bloqueLibre, 7, bloqueLibre, 8, 8}, {archivo7, archivo8Indexado}};
    comprobarFallo(asignarIndexada, disco, 1, 2, 1, Resultado::espacioInsuficiente);
    comprobarFallo(asignarIndexada, disco, 8, 1, 1, Resultado::archivoDuplicado);
    comprobarFallo(asignarIndexada, disco, 0, 1, 1, Resultado::identificadorInvalido);
    comprobarFallo(asignarIndexada, disco, 1, 0, 1, Resultado::tamanoInvalido);
    comprobarFallo(asignarIndexada, disco, 1, 1, 0, Resultado::tamanoInvalido);

    inicializarBloques(disco, kbPorMb);
    assert(asignarIndexada(disco, 1, 256, 1) == Resultado::exitosa);
    std::vector<std::uint32_t> referencias;
    for (std::uint32_t posicion = 1; posicion <= 256; ++posicion) {
        referencias.push_back(posicion);
    }
    comprobarIndice(disco, 0, referencias, 767);

    inicializarBloques(disco, kbPorMb);
    comprobarFallo(asignarIndexada, disco, 1, 257, 1, Resultado::capacidadIndiceExcedida);

    const auto maximo = std::numeric_limits<long long>::max();
    assert(asignarIndexada(disco, 1, maximo, maximo) == Resultado::exitosa);
    comprobarIndice(disco, 0, {1}, 1022);
}
