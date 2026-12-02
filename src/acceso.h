#ifndef ACCESO_H
#define ACCESO_H

#include "disco.h"

// Igual que en la asignación, se amplía el entero antes de convertir de KB a bytes.
using PosicionBytes = __int128_t;

struct ResultadoAcceso {
    std::size_t bloqueLogico;
    PosicionBytes desplazamiento;
    std::size_t bloqueFisico;
    std::uint64_t accesos;
};

// La posición en bytes comienza en cero y debe pertenecer a los datos del archivo.
std::optional<ResultadoAcceso> accederArchivo(const Archivo& archivo,
                                              PosicionBytes posicion, long long bloqueKb);

#endif
