#ifndef CONEX_CPU_H_
#define CONEX_CPU_H_

#include "main.h"
// #include "ciclo_instruccion.h"
#include <utils/pcb.h>

void* conectar_con_kernel_dispatch(void* id_cpu);
void conectar_con_kernel_interrupt(void* id_cpu);
void conectar_con_memoria(pcb* pcb_resultado);

extern pcb* PCB_CPU; //GLOBAL PCB
extern int conexion_memoria; //GLOBAL CONEXION MEMORIA
extern int conexion_kernel_dispatch; //GLOBAL CONEXION KERNEL DISPATCH

#endif