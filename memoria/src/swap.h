#ifndef SWAP_H_
#define SWAP_H_

#include "globales_memoria.h"
#include <commons/string.h>
#include "tabla_paginas.h"

void swapear(t_proceso* proceso);
void crear_r_swap(int pid, int cant_pag, int SEEK);

#endif