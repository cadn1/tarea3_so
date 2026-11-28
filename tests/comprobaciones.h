#ifndef COMPROBACIONES_H
#define COMPROBACIONES_H

#include "asignacion.h"

#include <cassert>

inline void comprobarArchivoIgual(const Archivo& actual, const Archivo& previo) {
    assert(actual.identificador == previo.identificador);
    assert(actual.tamanoKb == previo.tamanoKb);
    assert(actual.bloques == previo.bloques);
    assert(actual.bloqueInicial == previo.bloqueInicial);
    assert(actual.enlaces == previo.enlaces);
    assert(actual.indice.has_value() == previo.indice.has_value());
    if (previo.indice) {
        assert(actual.indice->posicion == previo.indice->posicion);
        assert(actual.indice->referencias == previo.indice->referencias);
    }
}

inline void comprobarDiscoIntacto(const Disco& disco, const Disco& anterior) {
    assert(disco.bloques == anterior.bloques);
    assert(disco.archivos.size() == anterior.archivos.size());
    for (std::size_t i = 0; i < disco.archivos.size(); ++i) {
        comprobarArchivoIgual(disco.archivos[i], anterior.archivos[i]);
    }
}

inline void comprobarFallo(decltype(&asignarContigua) asignar, Disco& disco,
                           int identificador, long long tamanoKb, long long bloqueKb,
                           ResultadoAsignacion esperado) {
    const Disco anterior = disco;
    assert(asignar(disco, identificador, tamanoKb, bloqueKb) == esperado);
    comprobarDiscoIntacto(disco, anterior);
}

#endif
