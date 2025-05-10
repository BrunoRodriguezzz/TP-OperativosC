#ifndef GLOBALES_CPU_H_
#define GLOBALES_CPU_H_

#include "main.h"

extern pcb* PCB_CPU; //GLOBAL PCB
extern int conexion_memoria; //GLOBAL CONEXION MEMORIA
extern int conexion_kernel_dispatch; //GLOBAL CONEXION KERNEL DISPATCH

extern sem_t sem_esperar_pcb;

#endif