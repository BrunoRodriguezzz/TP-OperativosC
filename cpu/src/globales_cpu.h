#ifndef GLOBALES_CPU_H_
#define GLOBALES_CPU_H_

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <threads.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <utils/pcb.h>

extern pcb* PCB_CPU; //GLOBAL PCB
extern atomic_int interrupt_flag;
extern int conexion_memoria; //GLOBAL CONEXION MEMORIA
extern int conexion_kernel_dispatch; //GLOBAL CONEXION KERNEL DISPATCH
extern int conexion_kernel_interrupt;
extern int CANT_ENTRADAS_TABLA;
extern int TAM_PAGINA;

extern sem_t sem_esperar_pcb;
extern pthread_mutex_t mutex_pcb;
extern pthread_mutex_t mutex_cache;
extern pthread_mutex_t mutex_tlb;
extern pthread_mutex_t mutex_mmu;
extern sem_t sem_ciclo_terminado;

extern int entradas_tlb;
extern char* algoritmo_tlb;

extern int entradas_cache;
extern char* reemplazo_cache;
extern int retardo_cache;

extern int cantidad_niveles;

#endif