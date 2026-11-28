#ifndef ASIGNACION_H
#define ASIGNACION_H

#include "disco.h"

enum class ResultadoAsignacion {
    exitosa,
    identificadorInvalido,
    archivoDuplicado,
    tamanoInvalido,
    espacioInsuficiente,
    fragmentacionExterna
};

// Devuelve cero si alguno de los tamaños no es positivo.
long long calcularBloquesNecesarios(long long tamanoKb, long long bloqueKb);
ResultadoAsignacion asignarContigua(Disco& disco, int identificador,
                                    long long tamanoKb, long long bloqueKb);
ResultadoAsignacion asignarEnlazada(Disco& disco, int identificador,
                                    long long tamanoKb, long long bloqueKb);

#endif
