#include "semaforos.h"

// --------- Semáforos ---------

sem_t habilitar_largo_plazo;

// --------- Mutex ---------

pthread_mutex_t cola_new = PTHREAD_MUTEX_INITIALIZER; // Mutex para proteger el acceso a la cola de procesos en NEW
pthread_mutex_t cola_SUSP_READY = PTHREAD_MUTEX_INITIALIZER; // Mutex para proteger el acceso a la cola de procesos en SUSP_READY

// --------- Funciones ---------

void inicializarSemaforos() { // TODO ir completando
    sem_init(&habilitar_largo_plazo, 0, 0); // Es un contador, se inicializa en 0 y se incrementa cuando se libera un proceso o se crea uno.
}

void destruirSemaforos() { // TODO ir completando
    sem_destroy(&habilitar_largo_plazo);
    pthread_mutex_destroy(&cola_new);
    pthread_mutex_destroy(&cola_SUSP_READY);
}
