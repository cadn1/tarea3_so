#ifndef ASIGNACION_CONTIGUA_H
#define ASIGNACION_CONTIGUA_H

#include <algorithm>
#include <vector>

inline constexpr int bloqueLibre = -1;

enum class EstadoAsignacionContigua {
    asignado,
    espacioInsuficiente,
    fragmentacionExterna
};

struct ResultadoAsignacionContigua {
    EstadoAsignacionContigua estado;
    long long bloqueInicial;
};

// La cantidad de bloques y el ID del archivo deben ser positivos.
inline ResultadoAsignacionContigua asignarContigua(
    std::vector<int>& bloques, long long bloquesNecesarios, int idArchivo) {
    long long libres = 0;
    long long consecutivos = 0;
    for (auto bloque = bloques.begin(); bloque != bloques.end(); ++bloque) {
        if (*bloque != bloqueLibre) {
            consecutivos = 0;
            continue;
        }
        ++libres;
        ++consecutivos;
        if (consecutivos == bloquesNecesarios) {
            const auto inicio = bloque - (bloquesNecesarios - 1);
            std::fill_n(inicio, bloquesNecesarios, idArchivo);
            return {EstadoAsignacionContigua::asignado, inicio - bloques.begin()};
        }
    }

    if (libres < bloquesNecesarios) {
        return {EstadoAsignacionContigua::espacioInsuficiente, -1};
    }
    return {EstadoAsignacionContigua::fragmentacionExterna, -1};
}

#endif
