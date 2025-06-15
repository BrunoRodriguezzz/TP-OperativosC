#ifndef SWAP_H_
#define SWAP_H_

#include "globales_memoria.h"
#include <commons/string.h>
#include "tabla_paginas.h"

void swap_in(t_proceso* proceso);
void crear_r_swap(int pid, int cant_pag, int SEEK);
void swap_out(int pid);
void cargar_informacion_en_memoria(FILE* archivo, t_registro_swap* registro);

#endif