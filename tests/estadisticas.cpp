#include "asignacion.h"
#include "estadisticas.h"

#include <cassert>
#include <cmath>

void comprobarDisco(const std::vector<int>& bloques, std::size_t libres, std::size_t ocupados,
                     std::size_t mayorTramo, double fragmentacion, double utilizacion) {
    const auto estadisticas = medirDisco(bloques);
    assert(estadisticas.libres == libres);
    assert(estadisticas.ocupados == ocupados);
    assert(estadisticas.mayorTramoLibre == mayorTramo);
    assert(std::abs(estadisticas.fragmentacionExterna - fragmentacion) < 0.0001);
    assert(std::abs(estadisticas.utilizacion - utilizacion) < 0.0001);
}

int main() {
    comprobarDisco({}, 0, 0, 0, 0, 0);
    comprobarDisco({-1, -1, -1, -1}, 4, 0, 4, 0, 0);
    comprobarDisco({1, 1, 2, 2}, 0, 4, 0, 0, 100);
    comprobarDisco({1, 1, -1, -1}, 2, 2, 2, 0, 50);
    comprobarDisco({-1, -1, 1, -1, 2, -1}, 4, 2, 2, 50, 100.0 / 3);

    Disco disco{{-1, -1, 1, -1, 2, -1}, {{1, 1, {2}}, {2, 1, {4}}}};
    assert(asignarContigua(disco, 3, 3, 1) == ResultadoAsignacion::fragmentacionExterna);
    comprobarDisco(disco.bloques, 4, 2, 2, 50, 100.0 / 3);
    assert(eliminarArchivo(disco, 2));
    comprobarDisco(disco.bloques, 5, 1, 3, 40, 100.0 / 6);

    inicializarBloques(disco, 4);
    assert(asignarIndexada(disco, 1, 1, 1) == ResultadoAsignacion::exitosa);
    comprobarDisco(disco.bloques, 2, 2, 2, 0, 50);
    assert(calcularPromedioAccesos(0, 0) == 0.0);
    assert(calcularPromedioAccesos(7, 2) == 3.5);
}
