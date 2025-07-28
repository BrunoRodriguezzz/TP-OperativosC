#include "utilsKernel/semaforos.h"

// --------- Semáforos ---------

sem_t habilitar_largo_plazo;
sem_t habilitar_corto_plazo_desalojo; // Semáforo que se usa con desalojo
sem_t nuevo_proceso_ready; // Semáforo que se usa para indicar que hay un nuevo proceso en READY, SE USA CUANDO NO HAY DESALOJO
sem_t CPU_disponible; // Semáforo que se usa para indicar que hay una CPU disponible, SE USA CUANDO NO HAY DESALOJO

// --------- Mutex ---------

pthread_mutex_t cola_new; // Mutex para proteger el acceso a la cola de procesos en NEW
pthread_mutex_t cola_ready; // Mutex para proteger el acceso a la cola de procesos en READY
pthread_mutex_t cola_SUSP_READY; // Mutex para proteger el acceso a la cola de procesos en SUSP_READY
pthread_mutex_t cola_exec; // Mutex para proteger el acceso a la cola de procesos en EXEC
pthread_mutex_t cola_exit; // Mutex para proteger el acceso a la cola de procesos en EXIT
pthread_mutex_t cola_block; // Mutex para proteger el acceso a la cola de procesos en BLOCK
pthread_mutex_t cola_susp_block; // Mutex para proteger el acceso a la cola de procesos en SUSP_BLOCK
pthread_mutex_t cola_conexionesIO; // Mutex para proteger el acceso a las conexiones de IO
pthread_mutex_t lista_CPU; // Mutex para proteger el acceso de las CPU
pthread_mutex_t lista_CPU_Interrupt; // Mutex para proteger el acceso de las CPU interrupt.
pthread_mutex_t diccionarioDispositivosIO;
pthread_mutex_t loggerMutex; // Mutex para proteger el acceso al logger y que no loguee de forma concurrente
pthread_mutex_t mutexProcesos; // Mutex para proteger el acceso a la lista de procesos
pthread_mutex_t temporizadorIDMutex; // Mutex para proteger el acceso a la variable global temporizadorID

pthread_mutex_t* lista_mutex[ESTADOS_CANTIDAD]; // ORDEN: NEW, READY, EXEC, BLOCKED, SUSP_BLOCKED, SUSP_READY, EXIT

// --------- Funciones ---------

void inicializarSemaforos() { // TODO ir completando
    // ----- Inicializo los semáforos -----
    sem_init(&habilitar_largo_plazo, 0, 0); // Es un contador, se inicializa en 0 y se incrementa cuando se libera un proceso o se crea uno.
    sem_init(&habilitar_corto_plazo_desalojo, 0, 0); // Semáforo que se usa con desalojo
    sem_init(&nuevo_proceso_ready, 0, 0); // Semáforo que se usa para indicar que hay un nuevo proceso en READY, SE USA CUANDO NO HAY DESALOJO
    sem_init(&CPU_disponible, 0, 0); // Semáforo que se usa para indicar que hay una CPU disponible, SE USA CUANDO NO HAY DESALOJO 

    // ----- Inicializo los mutex ----- 

    pthread_mutex_init(&cola_new, NULL);
    pthread_mutex_init(&cola_ready, NULL);
    pthread_mutex_init(&cola_SUSP_READY, NULL);
    pthread_mutex_init(&cola_exec, NULL);
    pthread_mutex_init(&cola_exit, NULL);
    pthread_mutex_init(&cola_conexionesIO, NULL);
    pthread_mutex_init(&cola_block, NULL);
    pthread_mutex_init(&cola_susp_block, NULL);
    pthread_mutex_init(&lista_CPU, NULL);
    pthread_mutex_init(&lista_CPU_Interrupt, NULL);
    pthread_mutex_init(&diccionarioDispositivosIO, NULL);
    pthread_mutex_init(&loggerMutex, NULL);
    pthread_mutex_init(&mutexProcesos, NULL); 


    inicializarVectorMutex(lista_mutex); // Inicializo el vector de mutexes para las colas de procesos
}

void destruirSemaforos() { // TODO ir completando
    sem_destroy(&habilitar_largo_plazo);
    sem_destroy(&habilitar_corto_plazo_desalojo);
    sem_destroy(&nuevo_proceso_ready);
    sem_destroy(&CPU_disponible);

    // ----- Destruyo los mutex -----
    pthread_mutex_destroy(&cola_new);
    pthread_mutex_destroy(&cola_SUSP_READY);
    pthread_mutex_destroy(&cola_ready);
    pthread_mutex_destroy(&cola_exec);
    pthread_mutex_destroy(&cola_exit);
    pthread_mutex_destroy(&cola_conexionesIO);
    pthread_mutex_destroy(&cola_block);
    pthread_mutex_destroy(&cola_susp_block);
}

void inicializarVectorMutex(pthread_mutex_t* vector[ESTADOS_CANTIDAD]) {
    vector[NEW] = &cola_new;
    vector[READY] = &cola_ready;
    vector[EXEC] = &cola_exec;
    vector[BLOCKED] = &cola_block;
    vector[SUSP_BLOCKED] = &cola_susp_block;
    vector[SUSP_READY] = &cola_SUSP_READY;
    vector[EXIT_ESTADO] = &cola_exit;
}