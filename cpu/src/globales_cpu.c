#include "globales_cpu.h"

pcb* PCB_CPU; //GLOBAL PCB
int conexion_memoria; //GLOBAL CONEXION MEMORIA
int conexion_kernel_dispatch; //GLOBAL CONEXION KERNEL DISPATCH

sem_t sem_esperar_pcb;