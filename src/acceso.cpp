#include "acceso.h"

std::optional<ResultadoAcceso> accederArchivo(const Archivo& archivo,
                                              PosicionBytes posicion, long long bloqueKb) {
    if (bloqueKb <= 0 || posicion < 0 ||
        posicion >= static_cast<PosicionBytes>(archivo.tamanoKb) * bytesPorKb) {
        return std::nullopt;
    }

    const bool enlazada = archivo.bloqueInicial != finCadena;
    const auto capacidad = static_cast<PosicionBytes>(bloqueKb) * bytesPorKb
                         - (enlazada ? bytesPorPuntero : 0);
    const auto logico = posicion / capacidad;
    if (logico >= archivo.bloques.size()) {
        return std::nullopt;
    }

    const auto bloqueLogico = static_cast<std::size_t>(logico);
    const auto desplazamiento = posicion % capacidad;
    if (enlazada) {
        auto bloque = archivo.bloqueInicial;
        for (std::size_t paso = 0; paso < bloqueLogico; ++paso) {
            const auto enlace = archivo.enlaces.find(bloque);
            if (enlace == archivo.enlaces.end() || enlace->second == finCadena) {
                return std::nullopt;
            }
            bloque = enlace->second;
        }
        return ResultadoAcceso{bloqueLogico, desplazamiento, bloque,
                               static_cast<std::uint64_t>(bloqueLogico) + 1};
    }

    if (archivo.indice) {
        const auto& referencias = archivo.indice->referencias;
        if (bloqueLogico >= referencias.size()) {
            return std::nullopt;
        }
        return ResultadoAcceso{bloqueLogico, desplazamiento, referencias[bloqueLogico], 2};
    }

    return ResultadoAcceso{bloqueLogico, desplazamiento, archivo.bloques.front() + bloqueLogico, 1};
}
