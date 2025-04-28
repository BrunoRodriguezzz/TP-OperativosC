#ifndef _SEMAFOROS_H_
#define _SEMAFOROS_H_

#include <semaphore.h>
#include <pthread.h>

extern sem_t habilitar_largo_plazo;
extern pthread_mutex_t cola_new; // Mutex para proteger el acceso a la cola de procesos en NEW

#endif /* _SEMAFOROS_H_ */