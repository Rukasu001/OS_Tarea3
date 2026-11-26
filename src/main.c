#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<time.h>

#include "disco.h"

int main() {
    int mb, kb, min_kb, max_kb, mecanismo;
    printf("Tamaño del disco (MB): ");
    scanf("%d", &mb);
    printf("Tamaño del bloque (KB): ");
    scanf("%d", &kb);
    printf("Tamaño mínimo de archivo (KB): ");
    scanf("%d", &min_kb);
    printf("Tamaño máximo de archivo (KB): ");
    scanf("%d", &max_kb);
    printf("Mecanismo de asignación (1 = contigua, 2 = enlazada, 3 = indexada): ");
    scanf("%d", &mecanismo);

    // validar datos
    if (mb <= 0 || kb <= 0) {
        printf("Error: el disco y el bloque deben ser mayores a 0\n");
        return 1;
    }
    if (kb > mb * 1024) {
        printf("Error: el bloque no puede ser más grande que el disco\n");
        return 1;
    }
    if (min_kb <= 0 || max_kb < min_kb) {
        printf("Error: el rango de archivos no es válido (mínimo > 0 y máximo >= mínimo)\n");
        return 1;
    }
    if (mecanismo < CONTIGUA || mecanismo > INDEXADA) {
        printf("Error: el mecanismo debe ser 1, 2 o 3\n");
        return 1;
    }
    // por ahora estan listas contigua y enlazada
    if (mecanismo == INDEXADA) {
        printf("Mecanismo todavía no implementado\n");
        return 1;
    }

    srand(time(NULL)); // seed para numeros aleatorios

    Disco *d = disco_crear(mb, kb);
    printf("Disco con %d bloques de %d bytes\n", d->n_bloques, d->tam_bloque);

    int siguiente_id = 0; // asignar id a archivos
    int resultado = OK;
    int creados = 0; // archivos que si se pudieron guardar
    int eliminados = 0;

    for(int t = 1; resultado == OK; t++) {
        sleep(1);

        // crear archivo cada 2 segundos
        if (t % 2 == 0) {
            Archivo a;
            a.id = siguiente_id;
            siguiente_id++;
            a.tam_bytes = (long)(min_kb + rand() % (max_kb - min_kb + 1)) * 1024;

            if (mecanismo == CONTIGUA) {
                resultado = asignar_contigua(d, &a);
            } else {
                resultado = asignar_enlazada(d, &a);
            }

            if (resultado == OK) {
                agregar_archivo(d, a);
                creados++;
                printf("[t=%ds] Archivo %d: %ld KB, %d bloques desde el %d\n",
                       t, a.id, a.tam_bytes / 1024, a.n_bloques, a.inicio);
                imprimir_disco(d);
            } else if (resultado == ERR_SIN_ESPACIO) {
                printf("[t=%ds] Archivo %d (%ld KB) no cabe: sin espacio\n",
                       t, a.id, a.tam_bytes / 1024);
            } else {
                printf("[t=%ds] Archivo %d (%ld KB) no cabe: fragmentación externa\n",
                       t, a.id, a.tam_bytes / 1024);
            }
        }

        // desde los 30 segundos, cada 5 segundos eliminar y acceder
        if (resultado == OK && t >= 30 && t % 5 == 0) {

            // eliminar un archivo al azar
            if (d->n_archivos > 0) {
                int pos = rand() % d->n_archivos; // posicion en la tabla
                Archivo a = d->archivos[pos];
                if (mecanismo == CONTIGUA) {
                    liberar_contigua(d, &a);
                } else {
                    liberar_enlazada(d, &a);
                }
                quitar_archivo(d, pos);
                eliminados++;
                printf("[t=%ds] Eliminado archivo %d: se liberan %d bloques desde el %d\n",
                       t, a.id, a.n_bloques, a.inicio);
                imprimir_disco(d);
            }

            // acceder a una posicion logica de un archivo al azar
            if (d->n_archivos > 0) {
                int pos = rand() % d->n_archivos;
                Archivo *a = &d->archivos[pos];
                long pos_logica = rand() % a->tam_bytes; // byte dentro del archivo
                int bloque_fisico;
                int accesos;
                int bloque_logico;
                if (mecanismo == CONTIGUA) {
                    bloque_logico = pos_logica / d->tam_bloque;
                    accesos = acceder_contigua(d, a, pos_logica, &bloque_fisico);
                } else {
                    bloque_logico = pos_logica / (d->tam_bloque - TAM_PUNTERO); // bloque sin el puntero
                    accesos = acceder_enlazada(d, a, pos_logica, &bloque_fisico);
                }
                printf("[t=%ds] Acceso archivo %d, byte %ld -> bloque lógico %d -> bloque físico %d (%d accesos)\n",
                       t, a->id, pos_logica, bloque_logico, bloque_fisico, accesos);
            }
        }
    }

    printf("Fin de simulación. Archivos creados: %d, eliminados: %d\n", creados, eliminados);
    disco_destruir(d);
    return 0;
}
