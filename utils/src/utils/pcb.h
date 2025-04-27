#ifndef PCB_H_
#define PCB_H_

#include <stdlib.h>
#include <utils/paquetes.h>
#include <commons/string.h>

typedef struct 
{
    int PID; //Unico por proceso
    int PC; 
}pcb;

pcb* crearPCB();

void enviarPCB(int conexion, pcb* pcb);
pcb* recibirPCB(int conexion);
void destruirPCB(pcb* PCB);

#endif