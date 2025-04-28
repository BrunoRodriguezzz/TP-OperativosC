#ifndef CONEX_CPU_H_
#define CONEX_CPU_H_

#include "main.h"

int conectar_con_kernel(char* id_cpu);
void* conectar_con_kernel_dispatch(char* id_cpu);
void conectar_con_kernel_interrupt(char* id_cpu);
void conectar_con_memoria(pcb* pcb_resultado);


#endif