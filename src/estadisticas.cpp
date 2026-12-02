#include "estadisticas.h"

#include <algorithm>

EstadisticasDisco medirDisco(const std::vector<int>& bloques) {
    EstadisticasDisco estadisticas{};
    std::size_t tramo = 0;
    for (const auto propietario : bloques) {
        if (propietario == bloqueLibre) {
            ++estadisticas.libres;
            ++tramo;
            estadisticas.mayorTramoLibre = std::max(estadisticas.mayorTramoLibre, tramo);
        } else {
            tramo = 0;
        }
    }

    estadisticas.ocupados = bloques.size() - estadisticas.libres;
    if (estadisticas.libres != 0) {
        estadisticas.fragmentacionExterna =
            (1.0 - static_cast<double>(estadisticas.mayorTramoLibre) / estadisticas.libres) * 100.0;
    }
    if (!bloques.empty()) {
        estadisticas.utilizacion = 100.0 * estadisticas.ocupados / bloques.size();
    }
    return estadisticas;
}

double calcularPromedioAccesos(std::uint64_t accesos, std::uint64_t operaciones) {
    return operaciones == 0 ? 0.0 : static_cast<double>(accesos) / operaciones;
}
