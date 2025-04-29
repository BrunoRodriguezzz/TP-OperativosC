#ifndef _SEMAFOROS_H_
#define _SEMAFOROS_H_

#include <semaphore.h>
#include <pthread.h>

extern sem_t habilitar_largo_plazo;
extern pthread_mutex_t cola_new; // Mutex para proteger el acceso a la cola de procesos en NEW
extern pthread_mutex_t cola_SUSP_READY; // Mutex para proteger el acceso a la cola de procesos en SUSP_READY

#endif /* _SEMAFOROS_H_ */