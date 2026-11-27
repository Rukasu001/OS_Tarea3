#include <stdlib.h>
#include "disco.h"

int asignar_indexada(Disco *d, Archivo *a) {

    // bloques de datos necesarios usando division redondeada hacia arriba
    int n = (a->tam_bytes + d->tam_bloque - 1) / d->tam_bloque;

    // se necesita un bloque mas para el indice
    if (n + 1 > d->bloques_libres) {
        return ERR_SIN_ESPACIO;
    }

    a->bloques = malloc(n * sizeof(int));
    a->indice = -1;
    int asignados = 0;

    // el primer bloque libre es el indice, los siguientes son de datos
    for (int i = 0; i < d->n_bloques && asignados < n; ++i) {
        if (d->dueno[i] == LIBRE) {
            d->dueno[i] = a->id;
            if (a->indice == -1) {
                a->indice = i;
            } else {
                a->bloques[asignados] = i; // anotar el bloque en el indice
                asignados++;
            }
        }
    }

    a->inicio = a->indice;
    a->n_bloques = n + 1; // datos + indice
    d->bloques_libres -= n + 1;
    return OK;
}

void liberar_indexada(Disco *d, Archivo *a) {
    d->dueno[a->indice] = LIBRE;
    // liberar cada bloque anotado en el indice
    for (int i = 0; i < a->n_bloques - 1; ++i) {
        d->dueno[a->bloques[i]] = LIBRE;
    }
    d->bloques_libres += a->n_bloques;
    free(a->bloques);
}

int acceder_indexada(Disco *d, Archivo *a, long pos_logica, int *bloque_fisico) {
    int bloque_logico = pos_logica / d->tam_bloque; // en que bloque del archivo esta el byte
    *bloque_fisico = a->bloques[bloque_logico]; // se busca en el indice
    return 2; // leer el indice y despues el bloque de datos
}
