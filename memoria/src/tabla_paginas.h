#ifndef TABLA_PAGINAS_H_
#define TABLA_PAGINAS_H_

#include <commons/collections/list.h>
#include "globales_memoria.h"
#include <math.h>
#include <stdlib.h>
#include <stdint.h> // For intptr_t
#include <unistd.h> // For usleep

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void tabla_paginas_crear(t_proceso* proceso);
int calcular_numero_paginas(int tamanioProceso);
int int_pow(int base, int exp);
t_tabla* crear_nivel(int nivel_restantes, int paginas_por_cubrir);
int conseguir_marco_libre();
char* int_to_string(int numero);
t_list* obtenerPaginasProceso(t_proceso* proceso);
void obtenerPaginas(t_list* paginas, t_tabla* tabla, char* pid_string);
t_list* obtenerContenido(t_list* paginas);
void marcar_como_libre_bitmap(t_list* paginas);
void cargar_pagina_en_memoria(void* pagina, int marco, int PID);
int conseguirFrame(t_tabla* tabla, t_list* infoFrame);

// Debugging
void imprimir_tabla_rec(t_tabla* tabla, int nivel_actual, int entrada_padre);
void tabla_paginas_imprimir(t_proceso* proceso);

#endif /* TABLA_PAGINAS_H_ */