# Simulador de Asignación de Archivos en Disco

## Descripción

Este proyecto es un simulador de la gestión de almacenamiento secundario. Muestra cómo un sistema operativo asigna los bloques de un disco a los archivos con tres mecanismos clásicos: **asignación contigua**, **asignación enlazada** y **asignación indexada**. Está escrito en C (estándar C17).

El disco se divide lógicamente en bloques de tamaño fijo. Durante la simulación se crean, eliminan y leen archivos de forma periódica. Los archivos no se crean físicamente: solo se simula qué bloques ocupa cada uno y dónde están en el disco.

El sistema modela:
1. **Disco lógico:** un arreglo de bloques que registra si cada bloque está libre o qué archivo lo ocupa. También guarda los punteros que se escriben dentro de los bloques en la asignación enlazada.
2. **Creación periódica:** cada 2 segundos se crea un archivo de tamaño aleatorio dentro del rango ingresado y se le asignan bloques según el mecanismo elegido. Se cuenta el espacio que ocupan los punteros y los bloques índice.
3. **Eliminación y acceso:** a partir de los 30 segundos, cada 5 segundos, se elimina un archivo al azar y se liberan sus bloques. Además, se accede a una posición lógica de otro archivo al azar: se muestra el bloque físico donde está y la cantidad de accesos que hicieron falta para encontrarlo.
4. **Fragmentación y término:** se registra la fragmentación externa del disco. La simulación termina cuando un archivo nuevo no cabe, ya sea porque no hay espacio suficiente o, en asignación contigua, porque la fragmentación externa lo impide. Al final se muestran estadísticas de la ejecución.

---

## Modo de uso

El programa no recibe argumentos por línea de comandos: pide los parámetros por entrada estándar al iniciar.

```bash
./simulador
```

### Parámetros de entrada

| Orden | Parámetro | Unidad | Restricción |
|---|---|---|---|
| 1 | Tamaño del disco | MB | Mayor a 0 |
| 2 | Tamaño de bloque | KB | Mayor a 0 y no mayor que el disco |
| 3 | Tamaño mínimo de archivo | KB | Mayor a 0 |
| 4 | Tamaño máximo de archivo | KB | Mayor o igual al mínimo |
| 5 | Mecanismo de asignación | — | `1` = contigua, `2` = enlazada, `3` = indexada |

En asignación indexada, además, el tamaño máximo de archivo no puede superar `(tamaño de bloque / 4) × tamaño de bloque` KB. Es lo que alcanza a referenciar un solo bloque índice (ver Decisiones de Diseño).

Si algún parámetro no es válido, incluido un valor no numérico, el programa muestra un mensaje de error y termina.

### Ejemplos de ejecución

Los parámetros pueden escribirse a mano o pasarse por un pipe:

* **Asignación contigua (disco de 1 MB, bloques de 4 KB, archivos de 4 a 40 KB):**
  ```bash
  printf "1\n4\n4\n40\n1\n" | ./simulador
  ```

* **Asignación enlazada con los mismos parámetros:**
  ```bash
  printf "1\n4\n4\n40\n2\n" | ./simulador
  ```

* **Asignación indexada con los mismos parámetros:**
  ```bash
  printf "1\n4\n4\n40\n3\n" | ./simulador
  ```

* **Disco que se llena antes de los 30 segundos (no alcanzan a ocurrir eliminaciones ni accesos):**
  ```bash
  printf "1\n4\n200\n300\n2\n" | ./simulador
  ```

Con los parámetros de los tres primeros ejemplos (256 bloques), cada simulación dura entre 1,5 y 2 minutos, y pasa los 30 segundos con margen.

### Salida del programa

* Cada evento se muestra con el segundo de la simulación en que ocurre: `[t=…s]`.
* Al crear o eliminar un archivo se dibuja el mapa del disco: un carácter por bloque, `.` para los bloques libres y una letra (`A`–`Z`) por archivo, 64 bloques por línea. El mapa solo se dibuja si el disco tiene 512 bloques o menos.
* Cada acceso muestra el byte leído, el bloque lógico, el bloque físico y la cantidad de accesos.
* Al terminar se muestran: los bloques usados y el porcentaje del disco, los archivos creados, eliminados y presentes al final, la fragmentación externa final y promedio, y el promedio de accesos por búsqueda.

---

## Archivos del Proyecto

El código fuente está en el directorio `src/`:

### `disco.h`
Define las constantes, las estructuras y los prototipos que comparten todos los módulos:
* Constantes `LIBRE` y `FIN` (bloque sin dueño y fin de cadena), `TAM_PUNTERO` (4 bytes), los mecanismos `CONTIGUA`, `ENLAZADA` e `INDEXADA`, y los códigos de retorno `OK`, `ERR_SIN_ESPACIO` y `ERR_FRAGMENTACION`.
* `Archivo`: id, tamaño en bytes, bloque inicial, cantidad de bloques y, en indexada, el bloque índice y la lista de bloques de datos (`bloques`).
* `Disco`: cantidad y tamaño de los bloques, contador de bloques libres, los arreglos `dueno` (a qué archivo pertenece cada bloque) y `siguiente` (puntero guardado en cada bloque), y la tabla dinámica de archivos existentes.

### `disco.c`
Maneja el disco y la tabla de archivos:
* `disco_crear()`: calcula la cantidad de bloques, reserva los arreglos y marca todos los bloques como libres.
* `disco_destruir()`: libera toda la memoria dinámica, incluidas las listas de bloques de los archivos indexados que quedaron en el disco.
* `imprimir_disco()`: dibuja el mapa del disco en la terminal.
* `agregar_archivo()` / `quitar_archivo()`: agregan y quitan archivos de la tabla. La tabla duplica su capacidad con `realloc` cuando se llena.
* `mayor_espacio_libre()`: recorre el disco y devuelve el largo del hueco más grande de bloques libres seguidos.
* `fragmentacion_externa()`: calcula el porcentaje de fragmentación externa.

### `contigua.c`
* `asignar_contigua()`: calcula los bloques necesarios y ubica el archivo con **worst-fit**, en el hueco libre más grande. Devuelve `ERR_SIN_ESPACIO` si no hay bloques suficientes en total, y `ERR_FRAGMENTACION` si los hay pero ningún hueco es lo bastante grande.
* `liberar_contigua()`: libera los bloques desde `inicio` hasta `inicio + n_bloques`.
* `acceder_contigua()`: calcula el bloque físico de forma directa (`inicio + bloque lógico`). Cuesta **1 acceso**.

### `enlazada.c`
* `asignar_enlazada()`: cada bloque guarda `tamaño de bloque − 4` bytes de datos, porque reserva 4 bytes para el puntero. Toma los primeros bloques libres que encuentra, aunque no estén seguidos, y los encadena en `siguiente`.
* `liberar_enlazada()`: recorre la cadena desde el primer bloque y libera cada bloque.
* `acceder_enlazada()`: recorre la cadena desde el inicio hasta el bloque lógico buscado. Llegar al bloque lógico *k* cuesta **k + 1 accesos**.

### `indexada.c`
* `asignar_indexada()`: reserva un bloque índice más los bloques de datos. El primer bloque libre que encuentra se usa como índice y los siguientes como datos. La lista `bloques` representa el contenido del bloque índice.
* `liberar_indexada()`: libera el bloque índice y cada bloque de datos anotado en él.
* `acceder_indexada()`: lee el bloque índice para obtener el bloque físico y luego lee el bloque de datos. Cuesta **2 accesos**.

### `main.c`
Punto de entrada del programa:
* Lee y valida los parámetros de entrada.
* Ejecuta el loop de simulación: cada vuelta representa un segundo (`sleep(1)`). Crea un archivo en los segundos pares y, desde t = 30, cada 5 segundos elimina un archivo, hace un acceso y registra la fragmentación externa.
* Cuando una asignación falla, termina el loop, muestra las estadísticas finales y libera la memoria.

---

## Compilación y Ejecución

Desde la raíz del repositorio, compilar con GCC usando las banderas exigidas:

```bash
gcc -Wall -Wextra -std=c17 -lpthread src/main.c src/disco.c src/contigua.c src/enlazada.c src/indexada.c -o simulador
```

El programa compila sin advertencias. No usa hilos; `-lpthread` se incluye solo porque lo exigen las banderas de compilación del curso.

Para ejecutar:

```bash
./simulador
```

---

## Decisiones de Diseño

### 1. Representación del disco con arreglos paralelos
El disco se representa con dos arreglos del tamaño de la cantidad de bloques:
* `dueno[i]`: id del archivo que ocupa el bloque `i`, o `LIBRE`. Sirve a la vez como registro de bloques libres y ocupados y para dibujar el mapa.
* `siguiente[i]`: simula el puntero escrito dentro del bloque `i`. Solo lo usa la asignación enlazada.

Además se mantiene un contador `bloques_libres`, para saber en O(1) si un archivo cabe sin recorrer el disco.

### 2. Asignación contigua con worst-fit
Entre los huecos donde cabe el archivo, se elige el **más grande**. La idea es que lo que sobra después de asignar quede lo más grande posible y sirva para archivos futuros. Para encontrarlo hay que recorrer el disco completo una vez (O(n) en la cantidad de bloques). La estrategia también deja ver claramente el efecto de la fragmentación externa: tarde o temprano los huecos grandes se agotan y un archivo no cabe aunque haya espacio libre suficiente.

### 3. Puntero de 4 bytes y costo de espacio
Se considera que un puntero ocupa 4 bytes:
* **Enlazada:** cada bloque pierde 4 bytes de capacidad, así que un archivo puede necesitar más bloques que en contigua.
* **Indexada:** un bloque índice guarda `tamaño de bloque / 4` punteros, y cuenta como un bloque ocupado más por archivo.

### 4. Un solo bloque índice por archivo
En asignación indexada, cada archivo usa exactamente un bloque índice. Esto acota el tamaño máximo de archivo a `(tamaño de bloque / 4)` bloques de datos; por ejemplo, 4096 KB con bloques de 4 KB. En vez de usar índices enlazados o multinivel, el programa valida ese límite al inicio y rechaza los rangos que lo superan.

### 5. Costo de acceso
La cantidad de accesos refleja cuántos bloques hay que leer para llegar al bloque buscado:

| Mecanismo | Accesos | Motivo |
|---|---|---|
| Contigua | 1 | El bloque físico se calcula directamente |
| Enlazada | k + 1 | Hay que seguir la cadena de punteros desde el primer bloque |
| Indexada | 2 | Se lee el bloque índice y luego el bloque de datos |

En enlazada, el acceso recorre realmente la cadena guardada en `siguiente`, igual que lo haría un disco real.

### 6. Medición de la fragmentación externa
La fragmentación externa se calcula como:

```
fragmentación = (1 − mayor hueco libre / bloques libres) × 100
```

Vale 0 % cuando todo el espacio libre está junto y se acerca a 100 % cuando está repartido en muchos huecos pequeños. Se registra cada 5 segundos desde t = 30, junto con las eliminaciones y los accesos. Al final se muestran el valor final y el promedio. En enlazada e indexada también se mide, pero no impide asignar, porque esos mecanismos no necesitan bloques seguidos.

### 7. Simulación del tiempo con un solo hilo
El tiempo se simula con un único loop en el que cada vuelta dura un segundo (`sleep(1)`) y un contador `t` lleva los segundos transcurridos. Los eventos se disparan según `t` (`t % 2 == 0` para crear; `t >= 30 && t % 5 == 0` para eliminar y acceder). Al no usar hilos, no hay condiciones de carrera sobre el disco y la ejecución es más simple de seguir y depurar.

### 8. Tabla de archivos dinámica
Como no se sabe de antemano cuántos archivos se crearán, la tabla empieza con capacidad para 16 y duplica su tamaño con `realloc` cuando se llena. Al eliminar un archivo, los siguientes se desplazan una posición, de modo que la tabla mantiene el orden de creación.

---

## Limitaciones Actuales

* **Tamaño máximo en indexada:** al usar un solo bloque índice, los archivos no pueden superar `(tamaño de bloque / 4) × tamaño de bloque` KB en asignación indexada.
* **Disco lleno antes de los 30 segundos:** si los archivos son muy grandes respecto del disco, la simulación termina antes de que empiecen las eliminaciones y los accesos. En ese caso no hay promedio de accesos ni de fragmentación.
* **Mapa del disco:** solo se dibuja con discos de 512 bloques o menos. Las letras se repiten cada 26 archivos (el archivo 0 y el 26 se ven como `A`).
* **Espacio sobrante:** si el tamaño del disco no es múltiplo del tamaño de bloque, el resto se descarta. Por ejemplo, 1 MB con bloques de 3 KB da 341 bloques y sobra 1 KB.
* **Entrada inválida:** ante un parámetro inválido el programa termina con un mensaje de error en lugar de volver a pedir el dato.
