#ifndef ESTADISTICAS_H
#define ESTADISTICAS_H

#include "disco.h"

struct EstadisticasDisco {
    std::size_t libres;
    std::size_t ocupados;
    std::size_t mayorTramoLibre;
    double fragmentacionExterna;
    double utilizacion;
};

// Cuenta los bloques libres y determina el mayor tramo libre en un recorrido.
EstadisticasDisco medirDisco(const std::vector<int>& bloques);
double calcularPromedioAccesos(std::uint64_t accesos, std::uint64_t operaciones);

#endif
