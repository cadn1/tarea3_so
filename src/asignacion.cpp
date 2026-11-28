#include "asignacion.h"

#include <algorithm>
#include <utility>

long long calcularBloquesNecesarios(long long tamanoKb, long long bloqueKb) {
    if (tamanoKb <= 0 || bloqueKb <= 0) {
        return 0;
    }

    return tamanoKb / bloqueKb + (tamanoKb % bloqueKb != 0);
}

ResultadoAsignacion asignarContigua(Disco& disco, int identificador,
                                    long long tamanoKb, long long bloqueKb) {
    if (identificador <= 0) {
        return ResultadoAsignacion::identificadorInvalido;
    }

    const auto duplicado = std::find_if(disco.archivos.cbegin(), disco.archivos.cend(),
                                       [identificador](const Archivo& archivo) {
                                           return archivo.identificador == identificador;
                                       });
    if (duplicado != disco.archivos.cend()) {
        return ResultadoAsignacion::archivoDuplicado;
    }

    const long long necesarios = calcularBloquesNecesarios(tamanoKb, bloqueKb);
    if (necesarios == 0) {
        return ResultadoAsignacion::tamanoInvalido;
    }
    if (static_cast<unsigned long long>(necesarios) > contarBloquesLibres(disco.bloques)) {
        return ResultadoAsignacion::espacioInsuficiente;
    }

    using Posicion = std::vector<int>::size_type;
    const auto cantidad = static_cast<Posicion>(necesarios);
    Posicion consecutivos = 0;
    for (Posicion posicion = 0; posicion < disco.bloques.size(); ++posicion) {
        if (disco.bloques[posicion] == bloqueLibre) {
            ++consecutivos;
        } else {
            consecutivos = 0;
        }

        if (consecutivos == cantidad) {
            const Posicion inicio = posicion - (cantidad - 1);
            Archivo archivo{identificador, tamanoKb, {}};
            archivo.bloques.reserve(cantidad);
            for (Posicion indice = inicio; indice <= posicion; ++indice) {
                archivo.bloques.push_back(indice);
            }

            // Las reservas de memoria terminan antes de marcar los bloques.
            disco.archivos.push_back(std::move(archivo));
            for (const auto indice : disco.archivos.back().bloques) {
                disco.bloques[indice] = identificador;
            }
            return ResultadoAsignacion::exitosa;
        }
    }

    return ResultadoAsignacion::fragmentacionExterna;
}
