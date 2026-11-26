#include "disco.h"

int asignar_enlazada(Disco *d, Archivo *a) {

    // cada bloque pierde 4 bytes por el puntero
    int datos_bloque = d->tam_bloque - TAM_PUNTERO;

    // bloques necesarios usando division redondeada hacia arriba
    int n = (a->tam_bytes + datos_bloque - 1) / datos_bloque;

    // no importa que los bloques esten separados
    if (n > d->bloques_libres) {
        return ERR_SIN_ESPACIO;
    }

    int anterior = -1; // ultimo bloque que se le dio al archivo
    int asignados = 0;

    // se toman los primeros bloques libres que aparezcan
    for (int i = 0; i < d->n_bloques && asignados < n; ++i) {
        if (d->dueno[i] == LIBRE) {
            d->dueno[i] = a->id;
            if (anterior == -1) {
                a->inicio = i; // primer bloque del archivo
            } else {
                d->siguiente[anterior] = i; // el bloque anterior apunta a este
            }
            anterior = i;
            asignados++;
        }
    }
    d->siguiente[anterior] = FIN; // el ultimo bloque no apunta a nada

    a->n_bloques = n;
    d->bloques_libres -= n;
    return OK;
}

void liberar_enlazada(Disco *d, Archivo *a) {
    int actual = a->inicio;
    // seguir la cadena desde el primer bloque hasta el final
    while (actual != FIN) {
        int sig = d->siguiente[actual]; // guardar el siguiente antes de borrar
        d->dueno[actual] = LIBRE;
        d->siguiente[actual] = FIN;
        actual = sig;
    }
    d->bloques_libres += a->n_bloques;
}

int acceder_enlazada(Disco *d, Archivo *a, long pos_logica, int *bloque_fisico) {
    int datos_bloque = d->tam_bloque - TAM_PUNTERO;
    int bloque_logico = pos_logica / datos_bloque; // en que bloque del archivo esta el byte

    // hay que recorrer la cadena desde el inicio
    int actual = a->inicio;
    int accesos = 1; // leer el primer bloque
    for (int i = 0; i < bloque_logico; ++i) {
        actual = d->siguiente[actual];
        accesos++;
    }
    *bloque_fisico = actual;
    return accesos;
}
