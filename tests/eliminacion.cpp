#include "comprobaciones.h"

void comprobarEliminacion(ResultadoAsignacion (*asignar)(Disco&, int, long long, long long),
                          std::size_t bloquesPorArchivo) {
    Disco disco;
    inicializarBloques(disco, 2 * bloquesPorArchivo);
    assert(!eliminarArchivo(disco, 1));
    assert(contarBloquesLibres(disco.bloques) == 2 * bloquesPorArchivo);

    assert(asignar(disco, 1, 16, 8) == ResultadoAsignacion::exitosa);
    assert(asignar(disco, 2, 16, 8) == ResultadoAsignacion::exitosa);
    const Archivo eliminado = disco.archivos.front();
    const Archivo conservado = disco.archivos.back();
    assert(eliminado.bloques.size() == bloquesPorArchivo);

    assert(eliminarArchivo(disco, 1));
    assert(disco.archivos.size() == 1);
    comprobarArchivoIgual(disco.archivos.front(), conservado);
    for (const auto posicion : eliminado.bloques) {
        assert(disco.bloques[posicion] == bloqueLibre);
    }
    for (const auto posicion : conservado.bloques) {
        assert(disco.bloques[posicion] == conservado.identificador);
    }
    const auto bloques = disco.bloques;
    assert(!eliminarArchivo(disco, 1));
    assert(disco.bloques == bloques);
    assert(disco.archivos.size() == 1);
    comprobarArchivoIgual(disco.archivos.front(), conservado);

    assert(asignar(disco, 3, 16, 8) == ResultadoAsignacion::exitosa);
    assert(disco.archivos.back().bloques == eliminado.bloques);
    comprobarArchivoIgual(disco.archivos.front(), conservado);
    assert(contarBloquesLibres(disco.bloques) == 0);
    assert(eliminarArchivo(disco, 2));
    assert(eliminarArchivo(disco, 3));
    assert(disco.archivos.empty());
    assert(contarBloquesLibres(disco.bloques) == 2 * bloquesPorArchivo);
}

int main() {
    comprobarEliminacion(asignarContigua, 2);
    comprobarEliminacion(asignarEnlazada, 3);
    comprobarEliminacion(asignarIndexada, 3);
}
