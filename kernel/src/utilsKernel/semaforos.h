#ifndef _SEMAFOROS_H_
#define _SEMAFOROS_H_

#include <semaphore.h>
#include <pthread.h>
#include <commons/collections/list.h>

extern sem_t habilitar_largo_plazo;
extern sem_t habilitar_corto_plazo_desalojo; // Semáforo que se usa con desalojo
extern sem_t nuevo_proceso_ready; // Semáforo que se usa para indicar que hay un nuevo proceso en READY, SE USA CUANDO NO HAY DESALOJO
extern sem_t CPU_disponible; // Semáforo que se usa para indicar que hay una CPU disponible, SE USA CUANDO NO HAY DESALOJO

// Semaforos mutex de colas
extern pthread_mutex_t cola_new; // Mutex para proteger el acceso a la cola de procesos en NEW
extern pthread_mutex_t cola_SUSP_READY; // Mutex para proteger el acceso a la cola de procesos en SUSP_READY
extern pthread_mutex_t cola_ready; // Mutex para proteger el acceso a la cola de procesos en READY
extern pthread_mutex_t cola_exec; // Mutex para proteger el acceso a la cola de procesos en EXEC
extern pthread_mutex_t cola_exit; // Mutex para proteger el acceso a la cola de procesos en EXIT
extern pthread_mutex_t cola_conexionesIO; // Mutex para proteger el acceso a las conexiones de IO
extern pthread_mutex_t cola_block; // Mutex para proteger el acceso a la cola de procesos en BLOCK
extern pthread_mutex_t cola_susp_block; // Mutex para proteger el acceso a la cola de procesos en SUSP_BLOCK
extern pthread_mutex_t lista_CPU;
extern pthread_mutex_t lista_CPU_Interrupt;
extern pthread_mutex_t diccionarioDispositivosIO;
extern pthread_mutex_t loggerMutex;
extern pthread_mutex_t mutexProcesos;

typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSP_BLOCKED,
    SUSP_READY,
    EXIT_ESTADO,
    ESTADOS_CANTIDAD
} estado_proceso;

extern pthread_mutex_t* lista_mutex[ESTADOS_CANTIDAD]; // ORDEN: NEW, READY, EXEC, BLOCKED, SUSP_BLOCKED, SUSP_READY, EXIT

void inicializarSemaforos();
void destruirSemaforos();
void inicializarVectorMutex(pthread_mutex_t* vector[ESTADOS_CANTIDAD]);

#endif /* _SEMAFOROS_H_ */