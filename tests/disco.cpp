#include "comprobaciones.h"

#include <algorithm>

void comprobarConteos(const Disco& disco, std::size_t libres, std::size_t ocupados) {
    const auto libresReales = contarBloquesLibres(disco.bloques);
    const auto ocupadosReales = static_cast<std::size_t>(
        std::count_if(disco.bloques.begin(), disco.bloques.end(),
                      [](int propietario) { return propietario > 0; }));
    assert(libresReales == libres);
    assert(ocupadosReales == ocupados);
    assert(libresReales + ocupadosReales == disco.bloques.size());
}

int main() {
    using Resultado = ResultadoAsignacion;
    Disco disco;
    assert(disco.archivos.empty());
    comprobarConteos(disco, 0, 0);
    comprobarFallo(asignarContigua, disco, 1, 1, 8, Resultado::espacioInsuficiente);

    inicializarBloques(disco, 5);
    assert(disco.bloques == std::vector<int>(5, bloqueLibre));
    comprobarConteos(disco, 5, 0);
    assert(asignarContigua(disco, 1, 16, 8) == Resultado::exitosa);
    assert(disco.archivos.size() == 1);
    const Archivo primero = disco.archivos.front();
    assert(primero.identificador == 1 && primero.tamanoKb == 16);
    assert((primero.bloques == std::vector<std::size_t>{0, 1}));
    assert((disco.bloques == std::vector<int>{1, 1, -1, -1, -1}));
    comprobarConteos(disco, 3, 2);

    comprobarFallo(asignarContigua, disco, 2, 25, 8, Resultado::espacioInsuficiente);
    comprobarFallo(asignarContigua, disco, 1, 8, 8, Resultado::archivoDuplicado);
    comprobarFallo(asignarContigua, disco, 0, 8, 8, Resultado::identificadorInvalido);
    comprobarFallo(asignarContigua, disco, bloqueLibre, 8, 8, Resultado::identificadorInvalido);
    comprobarFallo(asignarContigua, disco, 2, 0, 8, Resultado::tamanoInvalido);
    comprobarFallo(asignarContigua, disco, 2, 8, -1, Resultado::tamanoInvalido);

    assert(asignarContigua(disco, 2, 17, 8) == Resultado::exitosa);
    assert(disco.archivos.size() == 2);
    comprobarArchivoIgual(disco.archivos.front(), primero);
    assert(disco.archivos.back().identificador == 2 && disco.archivos.back().tamanoKb == 17);
    assert((disco.archivos.back().bloques == std::vector<std::size_t>{2, 3, 4}));
    assert((disco.bloques == std::vector<int>{1, 1, 2, 2, 2}));
    comprobarConteos(disco, 0, 5);
    comprobarFallo(asignarContigua, disco, 3, 1, 8, Resultado::espacioInsuficiente);

    inicializarBloques(disco, 5);
    assert(disco.archivos.empty());
    assert(disco.bloques == std::vector<int>(5, bloqueLibre));
    comprobarConteos(disco, 5, 0);
}
