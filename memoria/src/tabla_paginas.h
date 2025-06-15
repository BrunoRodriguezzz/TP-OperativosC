#ifndef TABLA_PAGINAS_H_
#define TABLA_PAGINAS_H_

#include <commons/collections/list.h>
#include "globales_memoria.h"
#include <math.h>
#include <stdlib.h>
#include <stdint.h> // For intptr_t

#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef enum {
    ENTRADA_TABLA,    // Apunta a otro nivel
    ENTRADA_MARCO     // Apunta a un marco físico
} tipo_entrada_t;

typedef struct entrada {
    tipo_entrada_t tipo;
    union {
        struct t_tabla* tabla;  // si es ENTRADA_TABLA
        int marco;              // si es ENTRADA_MARCO
    } ptr;
} t_entrada;

typedef struct t_tabla {
    t_list* entradas;  // lista de t_entrada*
} t_tabla;

void tabla_paginas_crear(t_proceso* proceso);
int calcular_numero_paginas(int tamanioProceso);
int int_pow(int base, int exp);
t_tabla* crear_nivel(int nivel_restantes, int paginas_por_cubrir);
void destruir_tabla(t_tabla* tabla);
int conseguir_marco_libre();
char* int_to_string(int numero);
t_list* obtenerPaginasProceso(t_proceso* proceso);
void obtenerPaginas(t_list* paginas, t_tabla* tabla);
t_list* obtenerContenido(t_list* paginas);
void marcar_como_libre_bitmap(t_list* paginas);
void marcar_paginas_ocupadas(t_tabla* tabla); // Marco las páginas ocupadas en el bitmap
void cargar_pagina_en_memoria(void* pagina, int marco, int PID);

// Debugging
void imprimir_tabla_rec(t_tabla* tabla, int nivel_actual, int entrada_padre);
void tabla_paginas_imprimir(t_proceso* proceso);

#endif /* TABLA_PAGINAS_H_ */