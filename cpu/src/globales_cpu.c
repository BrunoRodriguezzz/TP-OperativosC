#include "globales_cpu.h"

pcb* PCB_CPU; //GLOBAL PCB

//variable atomica para asegurar el acceso entre hilos sin necesitar un mutex
atomic_int interrupt_flag = ATOMIC_VAR_INIT(0);

// conexiones grobales
int conexion_memoria;
int conexion_kernel_dispatch;
int conexion_kernel_interrupt;
int CANT_ENTRADAS_TABLA;
int TAM_PAGINA;

// mas variables globales
int entradas_tlb;
char* algoritmo_tlb;

int entradas_cache;
char* reemplazo_cache;
int retardo_cache;
int cantidad_niveles;

// semaforos 
sem_t sem_esperar_pcb;
pthread_mutex_t mutex_pcb = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cache = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_tlb = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_mmu = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_ciclo_terminado;