#include "disco.h"

int asignar_contigua(Disco *d, Archivo *a) {

    // bloques necesarios usando division redondeada hacia arriba
    int n = (a->tam_bytes + d->tam_bloque - 1) / d->tam_bloque;

    if (n > d->bloques_libres) {
        return ERR_SIN_ESPACIO;
    }

    // algoritmo utilizado: worst-fit
    // se usa el espacio libre mas grande, asi lo que sobra queda como un espacio grande
    // que todavia sirve para otros archivos (en vez de dejar espacios chicos)

    int mejor_inicio = -1; // donde empieza el espacio mas grande visto
    int mejor_largo = 0; // cuanto mide dicho bloque
    int inicio = -1; // donde empieza bloque que se esta recorriendo
    int largo = 0; // cuanto se ha recorrido

    for (int i = 0; i < d->n_bloques; ++i) {
        if (d->dueno[i] == LIBRE) {
            if (largo == 0) {
                inicio = i; // empieza un espacio nuevo
            }
            largo++; // se avanza en el bloque
            if (largo > mejor_largo) { // se evalua si supera al mas grande hasta ahora
                mejor_largo = largo; // espacio mas grande hasta ahora
                mejor_inicio = inicio;
            }
        } else {
            largo = 0; // el espacio se corto
        }
    }

    // el espacio mas grande no es suficiente para el archivo
    if (mejor_largo < n) {
        return ERR_FRAGMENTACION;
    }

    // marcar bloques como ocupados por el archivo
    for (int i = mejor_inicio; i < mejor_inicio + n; ++i) {
        d->dueno[i] = a->id;
    }
    a->inicio = mejor_inicio;
    a->n_bloques = n;
    d->bloques_libres -= n;
    return OK;
}

void liberar_contigua(Disco *d, Archivo *a) {
    // los bloques del archivo van desde inicio hasta inicio + n_bloques
    for (int i = a->inicio; i < a->inicio + a->n_bloques; ++i) {
        d->dueno[i] = LIBRE;
    }
    d->bloques_libres += a->n_bloques;
}

int acceder_contigua(Disco *d, Archivo *a, long pos_logica, int *bloque_fisico) {
    int bloque_logico = pos_logica / d->tam_bloque; // en que bloque del archivo esta el byte
    *bloque_fisico = a->inicio + bloque_logico; // los bloques estan seguidos, se calcula directo
    return 1; // solo se lee el bloque buscado
}