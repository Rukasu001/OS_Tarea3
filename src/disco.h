#ifndef DISCO_H
#define DISCO_H

#define LIBRE -1
#define FIN -1 // ultimo bloque en enlazada
#define TAM_PUNTERO 4 // bytes del puntero en enlazada

// mecanismos de asignacion
#define CONTIGUA 1
#define ENLAZADA 2
#define INDEXADA 3

// codigos de error al asignar
#define OK 0
#define ERR_SIN_ESPACIO -1
#define ERR_FRAGMENTACION -2

typedef struct {
    int id;
    long tam_bytes; // tamano en bytes
    int inicio; // primer bloque
    int n_bloques; // cantidad de bloques que ocupa
    int indice; // bloque indice (indexada)
    int *bloques; // lo que guarda el bloque indice: los bloques de datos en orden
} Archivo;

typedef struct {
    int n_bloques; // cantidad de bloques
    int tam_bloque; // bytes
    int bloques_libres; // contador de bloques libres
    int *dueno;
    int *siguiente; // bloque que sigue a cada bloque (enlazada)

    Archivo *archivos; // archivos existentes
    int n_archivos; // numero de archivos
    int capacidad_archivos; // cuantos archivos caben en la memoria
} Disco;

// inicializar disco
Disco *disco_crear(int tam_mb, int tam_bloque_kb);

// liberar memoria ocupada por disco
void disco_destruir(Disco *d);

// imprimir disco en terminal
void imprimir_disco(Disco *d);

// agregar archivo a la lista de archivos
void agregar_archivo(Disco *d, Archivo a);

// quitar archivo de la lista de archivos (posicion en la tabla)
void quitar_archivo(Disco *d, int pos);

// cantidad de bloques del espacio libre seguido mas grande
int mayor_espacio_libre(Disco *d);

// porcentaje de fragmentacion externa del disco
double fragmentacion_externa(Disco *d);

// asignacion contigua
int asignar_contigua(Disco *d, Archivo *a);

// liberar bloques de un archivo contiguo
void liberar_contigua(Disco *d, Archivo *a);

// buscar el bloque fisico de una posicion logica, retorna cantidad de accesos
int acceder_contigua(Disco *d, Archivo *a, long pos_logica, int *bloque_fisico);

// asignacion enlazada
int asignar_enlazada(Disco *d, Archivo *a);

// liberar bloques de un archivo enlazado recorriendo la cadena
void liberar_enlazada(Disco *d, Archivo *a);

// buscar el bloque fisico recorriendo la cadena, retorna cantidad de accesos
int acceder_enlazada(Disco *d, Archivo *a, long pos_logica, int *bloque_fisico);

// asignacion indexada
int asignar_indexada(Disco *d, Archivo *a);

// liberar bloque indice y bloques de datos
void liberar_indexada(Disco *d, Archivo *a);

// buscar el bloque fisico en el bloque indice, retorna cantidad de accesos
int acceder_indexada(Disco *d, Archivo *a, long pos_logica, int *bloque_fisico);

#endif