#ifndef GLOBALES_CPU_H_
#define GLOBALES_CPU_H_

#include "main.h"
#include <stdatomic.h>

extern pcb* PCB_CPU; //GLOBAL PCB
extern atomic_int interrupt_flag;
extern int conexion_memoria; //GLOBAL CONEXION MEMORIA
extern int conexion_kernel_dispatch; //GLOBAL CONEXION KERNEL DISPATCH
extern int conexion_kernel_interrupt;

extern sem_t sem_esperar_pcb;

#endif