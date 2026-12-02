#include "asignacion.h"

#include <algorithm>
#include <utility>

long long calcularBloquesNecesarios(long long tamanoKb, long long bloqueKb) {
    if (tamanoKb <= 0 || bloqueKb <= 0) {
        return 0;
    }

    return tamanoKb / bloqueKb + (tamanoKb % bloqueKb != 0);
}

namespace {
ResultadoAsignacion validarArchivo(const Disco& disco, int identificador,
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

    if (tamanoKb <= 0 || bloqueKb <= 0) {
        return ResultadoAsignacion::tamanoInvalido;
    }
    return ResultadoAsignacion::exitosa;
}

void registrarArchivo(Disco& disco, Archivo&& archivo) {
    // El registro puede reservar memoria. La escritura de propietarios no.
    disco.archivos.push_back(std::move(archivo));
    const auto& registrado = disco.archivos.back();
    for (const auto indice : registrado.bloques) {
        disco.bloques[indice] = registrado.identificador;
    }
}
}

ResultadoAsignacion asignarContigua(Disco& disco, int identificador,
                                    long long tamanoKb, long long bloqueKb) {
    const auto validacion = validarArchivo(disco, identificador, tamanoKb, bloqueKb);
    if (validacion != ResultadoAsignacion::exitosa) {
        return validacion;
    }
    const long long necesarios = calcularBloquesNecesarios(tamanoKb, bloqueKb);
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

            registrarArchivo(disco, std::move(archivo));
            return ResultadoAsignacion::exitosa;
        }
    }

    return ResultadoAsignacion::fragmentacionExterna;
}

ResultadoAsignacion asignarEnlazada(Disco& disco, int identificador,
                                    long long tamanoKb, long long bloqueKb) {
    const auto validacion = validarArchivo(disco, identificador, tamanoKb, bloqueKb);
    if (validacion != ResultadoAsignacion::exitosa) {
        return validacion;
    }

    // El compilador del proyecto permite ampliar antes de multiplicar por 1024.
    const auto bytesArchivo = static_cast<__uint128_t>(tamanoKb) * bytesPorKb;
    const auto capacidadUtil = static_cast<__uint128_t>(bloqueKb) * bytesPorKb - bytesPorPuntero;
    const auto necesarios = bytesArchivo / capacidadUtil + (bytesArchivo % capacidadUtil != 0);
    if (necesarios > contarBloquesLibres(disco.bloques)) {
        return ResultadoAsignacion::espacioInsuficiente;
    }
    if (necesarios > finCadena) {
        return ResultadoAsignacion::limiteDeReferencias;
    }

    Archivo archivo{identificador, tamanoKb, {}};
    for (std::vector<int>::size_type indice = 0;
         indice < disco.bloques.size() && indice < finCadena && archivo.bloques.size() < necesarios;
         ++indice) {
        if (disco.bloques[indice] == bloqueLibre) {
            archivo.bloques.push_back(indice);
        }
    }
    if (archivo.bloques.size() < necesarios) {
        return ResultadoAsignacion::limiteDeReferencias;
    }

    archivo.bloqueInicial = static_cast<EnlaceBloque>(archivo.bloques.front());
    archivo.enlaces.reserve(archivo.bloques.size());
    auto siguiente = finCadena;
    for (auto indice = archivo.bloques.crbegin(); indice != archivo.bloques.crend(); ++indice) {
        const auto actual = static_cast<EnlaceBloque>(*indice);
        archivo.enlaces.emplace(actual, siguiente);
        siguiente = actual;
    }
    registrarArchivo(disco, std::move(archivo));
    return ResultadoAsignacion::exitosa;
}

ResultadoAsignacion asignarIndexada(Disco& disco, int identificador,
                                    long long tamanoKb, long long bloqueKb) {
    const auto validacion = validarArchivo(disco, identificador, tamanoKb, bloqueKb);
    if (validacion != ResultadoAsignacion::exitosa) {
        return validacion;
    }

    constexpr auto referenciasPorKb = bytesPorKb / bytesPorPuntero;
    const auto datos = static_cast<unsigned long long>(
        calcularBloquesNecesarios(tamanoKb, bloqueKb));
    const auto capacidadIndice = static_cast<__uint128_t>(bloqueKb) * referenciasPorKb;
    if (datos > capacidadIndice) {
        return ResultadoAsignacion::capacidadIndiceExcedida;
    }

    const auto total = datos + 1;
    if (total > contarBloquesLibres(disco.bloques)) {
        return ResultadoAsignacion::espacioInsuficiente;
    }

    Archivo archivo{identificador, tamanoKb, {}};
    constexpr auto referenciaMaxima = std::numeric_limits<std::uint32_t>::max();
    for (std::vector<int>::size_type posicion = 0;
         posicion < disco.bloques.size() && posicion <= referenciaMaxima &&
         archivo.bloques.size() < total;
         ++posicion) {
        if (disco.bloques[posicion] == bloqueLibre) {
            archivo.bloques.push_back(posicion);
        }
    }
    if (archivo.bloques.size() < total) {
        return ResultadoAsignacion::limiteDeReferencias;
    }

    archivo.indice = BloqueIndice{archivo.bloques.front(),
                                  {archivo.bloques.cbegin() + 1, archivo.bloques.cend()}};
    registrarArchivo(disco, std::move(archivo));
    return ResultadoAsignacion::exitosa;
}
