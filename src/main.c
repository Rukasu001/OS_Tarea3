#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<time.h>

#include "disco.h"

int main() {
    int mb = 0, kb = 0, min_kb = 0, max_kb = 0, mecanismo = 0;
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
    // en indexada el archivo tiene que caber en un solo bloque indice
    if (mecanismo == INDEXADA) {
        long punteros = (kb * 1024) / TAM_PUNTERO; // cuantos bloques puede anotar el indice
        if ((long)max_kb > punteros * kb) {
            printf("Error: en indexada el archivo máximo es %ld KB con bloques de %d KB\n", punteros * kb, kb);
            return 1;
        }
    }

    srand(time(NULL)); // seed para numeros aleatorios

    Disco *d = disco_crear(mb, kb);
    printf("Disco con %d bloques de %d bytes\n", d->n_bloques, d->tam_bloque);

    int siguiente_id = 0; // asignar id a archivos
    int resultado = OK;
    int creados = 0; // archivos que si se pudieron guardar
    int eliminados = 0;
    long total_accesos = 0; // para el promedio de accesos
    int n_accesos = 0;
    double suma_frag = 0; // para el promedio de fragmentacion
    int n_frag = 0;

    for(int t = 1; resultado == OK; t++) {
        sleep(1);

        // crear archivo cada 2 segundos
        if (t % 2 == 0) {
            Archivo a;
            a.id = siguiente_id;
            siguiente_id++;
            a.tam_bytes = (long)(min_kb + rand() % (max_kb - min_kb + 1)) * 1024;
            a.bloques = NULL; // solo se usa en indexada

            if (mecanismo == CONTIGUA) {
                resultado = asignar_contigua(d, &a);
            } else if (mecanismo == ENLAZADA) {
                resultado = asignar_enlazada(d, &a);
            } else {
                resultado = asignar_indexada(d, &a);
            }

            if (resultado == OK) {
                agregar_archivo(d, a);
                creados++;
                if (mecanismo == INDEXADA) {
                    printf("[t=%ds] Archivo %d: %ld KB, %d bloques con índice en el %d\n",
                           t, a.id, a.tam_bytes / 1024, a.n_bloques, a.indice);
                } else {
                    printf("[t=%ds] Archivo %d: %ld KB, %d bloques desde el %d\n",
                           t, a.id, a.tam_bytes / 1024, a.n_bloques, a.inicio);
                }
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
                } else if (mecanismo == ENLAZADA) {
                    liberar_enlazada(d, &a);
                } else {
                    liberar_indexada(d, &a);
                }
                quitar_archivo(d, pos);
                eliminados++;
                printf("[t=%ds] Eliminado archivo %d: se liberan %d bloques\n",
                       t, a.id, a.n_bloques);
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
                } else if (mecanismo == ENLAZADA) {
                    bloque_logico = pos_logica / (d->tam_bloque - TAM_PUNTERO); // bloque sin el puntero
                    accesos = acceder_enlazada(d, a, pos_logica, &bloque_fisico);
                } else {
                    bloque_logico = pos_logica / d->tam_bloque;
                    accesos = acceder_indexada(d, a, pos_logica, &bloque_fisico);
                }
                printf("[t=%ds] Acceso archivo %d, byte %ld -> bloque lógico %d -> bloque físico %d (%d accesos)\n",
                       t, a->id, pos_logica, bloque_logico, bloque_fisico, accesos);
                total_accesos += accesos;
                n_accesos++;
            }

            // registro de fragmentacion externa
            double frag = fragmentacion_externa(d);
            suma_frag += frag;
            n_frag++;
            printf("[t=%ds] Fragmentación externa: %.2f%% (%d bloques libres, mayor espacio libre de %d bloques)\n",
                   t, frag, d->bloques_libres, mayor_espacio_libre(d));
        }
    }

    // estadisticas finales
    int usados = d->n_bloques - d->bloques_libres;
    printf("\n===== Fin de simulación =====\n");
    printf("Bloques usados: %d de %d (%.2f%% del disco)\n",
           usados, d->n_bloques, (double)usados / d->n_bloques * 100);
    printf("Archivos creados: %d\n", creados);
    printf("Archivos eliminados: %d\n", eliminados);
    printf("Archivos en el disco al final: %d\n", d->n_archivos);
    printf("Fragmentación externa final: %.2f%%\n", fragmentacion_externa(d));
    if (n_frag > 0) {
        printf("Fragmentación externa promedio: %.2f%%\n", suma_frag / n_frag);
    }
    if (n_accesos > 0) {
        printf("Promedio de accesos para encontrar un bloque: %.2f (%d búsquedas)\n",
               (double)total_accesos / n_accesos, n_accesos);
    } else {
        printf("No se alcanzó a hacer ningún acceso\n");
    }
    disco_destruir(d);
    return 0;
}
