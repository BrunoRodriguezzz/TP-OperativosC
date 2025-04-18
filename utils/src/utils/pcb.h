#ifndef PCB_H_
#define PCB_H_

#include <commons/temporal.h>
#include <stdlib.h>
#include <utils/paquetes.h>
#include <commons/string.h>

typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSP_READY,
    SUSP_BLOCKED,
    EXIT,
    ESTADOS_CANTIDAD
} estado_proceso;

typedef struct 
{
    int PID; //Unico por proceso
    int PC; 
    int metricas[ESTADOS_CANTIDAD]; // Contador de veces que estuvo en cada estado
}pcb;

extern t_dictionary* diccionarioTemporizadores;

pcb* crearPCB(int PC);
void inicializarMetricas(int vector[ESTADOS_CANTIDAD]);
void enviarPCB(int conexion, pcb* pcb);
pcb* recibirPCB(int conexion);
void destruirPCB(pcb* PCB);
void eliminarTemporizador(char* id);
void destruir_temporizadores(void* ptr);
void aumentarContadorEnEstado(estado_proceso ESTADO, pcb* pcb);

#endif