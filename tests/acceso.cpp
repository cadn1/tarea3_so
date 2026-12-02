#include "acceso.h"
#include "asignacion.h"

#include <cassert>

void comprobarAcceso(const Archivo& archivo, PosicionBytes posicion, std::size_t logico,
                     PosicionBytes desplazamiento, std::size_t fisico, std::uint64_t accesos,
                     long long bloqueKb = 1) {
    const auto resultado = accederArchivo(archivo, posicion, bloqueKb);
    assert(resultado);
    assert(resultado->bloqueLogico == logico);
    assert(resultado->desplazamiento == desplazamiento);
    assert(resultado->bloqueFisico == fisico);
    assert(resultado->accesos == accesos);
}

void comprobarPosicionesInvalidas(const Archivo& archivo) {
    const auto fin = static_cast<PosicionBytes>(archivo.tamanoKb) * bytesPorKb;
    assert(!accederArchivo(archivo, -1, 1));
    assert(!accederArchivo(archivo, fin, 1));
    assert(!accederArchivo(archivo, fin + 1, 1));
    assert(!accederArchivo(archivo, 0, 0));
}

int main() {
    Disco disco;
    inicializarBloques(disco, 5);
    assert(asignarContigua(disco, 1, 1, 1) == ResultadoAsignacion::exitosa);
    assert(asignarContigua(disco, 2, 3, 1) == ResultadoAsignacion::exitosa);
    const auto& contiguo = disco.archivos.back();
    comprobarAcceso(contiguo, 0, 0, 0, 1, 1);
    comprobarAcceso(contiguo, 1024, 1, 0, 2, 1);
    comprobarAcceso(contiguo, 3071, 2, 1023, 3, 1);
    comprobarPosicionesInvalidas(contiguo);

    inicializarBloques(disco, 5);
    disco.bloques[3] = 99;
    assert(asignarEnlazada(disco, 1, 3, 1) == ResultadoAsignacion::exitosa);
    auto enlazado = disco.archivos.back();
    comprobarAcceso(enlazado, 0, 0, 0, 0, 1);
    comprobarAcceso(enlazado, 1019, 0, 1019, 0, 1);
    comprobarAcceso(enlazado, 1020, 1, 0, 1, 2);
    comprobarAcceso(enlazado, 3071, 3, 11, 4, 4);
    comprobarPosicionesInvalidas(enlazado);
    enlazado.enlaces.erase(enlazado.bloqueInicial);
    assert(!accederArchivo(enlazado, 1020, 1));

    inicializarBloques(disco, 5);
    disco.bloques[3] = 99;
    assert(asignarIndexada(disco, 1, 3, 1) == ResultadoAsignacion::exitosa);
    const auto& indexado = disco.archivos.back();
    comprobarAcceso(indexado, 0, 0, 0, 1, 2);
    comprobarAcceso(indexado, 1024, 1, 0, 2, 2);
    comprobarAcceso(indexado, 3071, 2, 1023, 4, 2);
    comprobarPosicionesInvalidas(indexado);

    inicializarBloques(disco, 1);
    const auto maximo = std::numeric_limits<long long>::max();
    assert(asignarContigua(disco, 1, maximo, maximo) == ResultadoAsignacion::exitosa);
    const auto ultimoByte = static_cast<PosicionBytes>(maximo) * bytesPorKb - 1;
    comprobarAcceso(disco.archivos.back(), ultimoByte, 0, ultimoByte, 0, 1, maximo);
    assert(!accederArchivo(disco.archivos.back(), ultimoByte + 1, maximo));
}
