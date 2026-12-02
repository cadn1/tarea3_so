#include "asignacion.h"

#include <new>

ResultadoAsignacion asignarConFallo(Disco& disco, int identificador,
                                   long long tamanoKb, long long bloqueKb) {
    if (identificador == 2) {
        throw std::bad_alloc{};
    }
    return asignarContigua(disco, identificador, tamanoKb, bloqueKb);
}

// Solo el ejecutable de prueba sustituye la función elegida por el simulador.
#define asignarContigua asignarConFallo
#include "../src/main.cpp"
#undef asignarContigua
