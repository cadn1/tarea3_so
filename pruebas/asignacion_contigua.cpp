#include "../src/asignacion_contigua.h"

#include <cassert>
#include <iostream>
#include <vector>

int main() {
    constexpr int idArchivo = 1;

    std::vector<int> discoConTramo{-1, -1, 7, -1, -1, -1};
    const std::vector<int> discoAsignado{-1, -1, 7, 1, 1, 1};
    const auto asignacion = asignarContigua(discoConTramo, 3, idArchivo);
    assert(asignacion.estado == EstadoAsignacionContigua::asignado);
    assert(asignacion.bloqueInicial == 3);
    assert(discoConTramo == discoAsignado);
    std::cout << "Caso 1: asignado desde el índice 3. Vector [-1, -1, 7, 1, 1, 1].\n";

    const std::vector<int> discoFragmentado{-1, -1, 7, -1, -1, 8};
    auto discoParaTres = discoFragmentado;
    const auto fragmentacion = asignarContigua(discoParaTres, 3, idArchivo);
    assert(fragmentacion.estado == EstadoAsignacionContigua::fragmentacionExterna);
    assert(discoParaTres == discoFragmentado);
    std::cout << "Caso 2: fragmentación externa. Vector intacto.\n";

    auto discoParaCinco = discoFragmentado;
    const auto sinEspacio = asignarContigua(discoParaCinco, 5, idArchivo);
    assert(sinEspacio.estado == EstadoAsignacionContigua::espacioInsuficiente);
    assert(discoParaCinco == discoFragmentado);
    std::cout << "Caso 3: espacio insuficiente. Vector intacto.\n";
}
