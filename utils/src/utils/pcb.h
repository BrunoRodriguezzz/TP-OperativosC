#ifndef PCB_H_
#define PCB_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <semaphore.h>
#include <pthread.h>
#include <unistd.h>
#include "paquetes.h"

typedef struct {
    int PID; //Unico por proceso
    int PC; 
}pcb;

pcb* crearPCB();

void enviarPCB(int conexion, pcb* pcb);
pcb* recibirPCB(int conexion);
void destruirPCB(pcb* PCB);
void enviarPCB_a_memoria(pcb* pcb_resultado, int socket_memoria);

#endif