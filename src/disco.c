#include <stdio.h>
#include <stdlib.h>
#include "disco.h"

// inicializar disco con parametros
Disco *disco_crear(int tam_mb, int tam_bloque_kb) {
    
    Disco *d = malloc(sizeof(Disco));
    d->tam_bloque = tam_bloque_kb * 1024; // pasar de kb a bytes
    d->n_bloques = (tam_mb * 1024) / tam_bloque_kb; // calculo de bloques
    d->dueno = malloc(d->n_bloques * sizeof(int)); // reservar memoria para arreglo dueno[] de cada bloque   

    d->siguiente = malloc(d->n_bloques * sizeof(int)); // punteros para enlazada

    for (int i=0; i < d->n_bloques; ++i) {
        d->dueno[i] = LIBRE; // todos los bloques estan libres
        d->siguiente[i] = FIN; // ningun bloque apunta a otro todavia
    }

    d->bloques_libres = d->n_bloques; // al inicio todo esta libre

    d->n_archivos = 0;
    d->capacidad_archivos = 16;
    d->archivos = malloc(d->capacidad_archivos * sizeof(Archivo));

    return d;

} 

// liberar memoria ocupada por disco
void disco_destruir(Disco *d) {
    // liberar las listas de bloques de los archivos indexados que quedaron
    for (int i = 0; i < d->n_archivos; ++i) {
        free(d->archivos[i].bloques);
    }
    free(d->dueno);
    free(d->siguiente);
    free(d->archivos);
    free(d);
}

void imprimir_disco(Disco *d) {
    if (d->n_bloques > 512) {
        return; // demasiado grande para mostrar en terminal
    }
    for (int i = 0; i < d->n_bloques; ++i) {
        if (d->dueno[i] == LIBRE) {
            printf(".");
        } else {
            printf("%c", 'A' + d->dueno[i] % 26); // recorrer abecedario
        }

        // salto de linea cada 64 bloques
        if ((i + 1) % 64 == 0) {
            printf("\n");
        }
    }
    printf("\n");
}

void agregar_archivo(Disco *d, Archivo a) {
    // agrandar tabla si esta llena
    if (d->n_archivos == d->capacidad_archivos) {
        // duplicar capacidad
        d->capacidad_archivos *= 2;
        // agregar memoria
        d->archivos = realloc(d->archivos, d->capacidad_archivos * sizeof(Archivo));
    }
    // agregar archivo al disco
    d->archivos[d->n_archivos] = a;
    d->n_archivos++;
}

void quitar_archivo(Disco *d, int pos) {
    // mover los archivos que estan despues una posicion hacia atras
    for (int i = pos; i < d->n_archivos - 1; ++i) {
        d->archivos[i] = d->archivos[i + 1];
    }
    d->n_archivos--;
}
int mayor_espacio_libre(Disco *d) {
    int mayor = 0;
    int largo = 0; // espacio libre que se esta recorriendo
    for (int i = 0; i < d->n_bloques; ++i) {
        if (d->dueno[i] == LIBRE) {
            largo++;
            if (largo > mayor) {
                mayor = largo;
            }
        } else {
            largo = 0;
        }
    }
    return mayor;
}

double fragmentacion_externa(Disco *d) {
    if (d->bloques_libres == 0) {
        return 0; // no hay espacio libre que este fragmentado
    }
    // porcentaje de espacio libre que no esta en el espacio mas grande
    return (1.0 - (double)mayor_espacio_libre(d) / d->bloques_libres) * 100;
}
