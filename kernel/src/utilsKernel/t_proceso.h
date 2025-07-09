#ifndef _T_PROCESO_H
#define _T_PROCESO_H

#include <utilsKernel/semaforos.h>
#include <utilsKernel/conexionesKernel.h>
#include <utilsKernel/configKernel.h>
#include <utils/pcb.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/temporal.h>
#include <inttypes.h>

//Declaración de cada una de las colas de procesos como un diccionario.
extern t_dictionary* diccionarioColasDeEstados;

typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSP_READY,
    SUSP_BLOCKED,
    EXIT_ESTADO,
    ESTADOS_CANTIDAD
} estado_proceso;

typedef struct { // Esta es la informacion que maneja el Kernel del proceso.
    pcb* pcb; // PCB del proceso
    char* rutaArchivoPseudocodigo;
    int tamanioProceso;
    int64_t estimacion; // Es int64_t porq es lo que me devuelve el temporizador.
    int metricas[ESTADOS_CANTIDAD]; // Contador de veces que estuvo en cada estado.
    int64_t tiempos[ESTADOS_CANTIDAD]; // Tiempo que estuvo en cada estado.
    t_temporal* temporizador; // Temporizador propio del proceso. 
    estado_proceso estadoActual; // Estado actual del proceso
} t_proceso;

t_proceso* crearProceso(char* rutaArchivoPseudocodigo, int tamanioProceso);
void destruirProceso(t_proceso* proceso);
void inicializarDiccionarioEstados();
void inicializarMetricas(int vector[ESTADOS_CANTIDAD]);
void aumentarContadorEnEstado(estado_proceso ESTADO, t_proceso* proceso);
void inicializarTiempos(int64_t vector[ESTADOS_CANTIDAD]);
bool ordenTamanio(void* a, void* b);
void agregarNew(t_proceso* proceso);
void pasarProcesoAReady(t_proceso* proceso, estado_proceso estadoAnterior);
void finalizarProceso(void* arg);
bool informarFinalizacionProceso(int pid);
void actualizarMetricas(estado_proceso estadoActual, estado_proceso estadoNuevo, t_proceso* proceso);
void logearCambioEstado(t_proceso *proceso, estado_proceso estadoActual, estado_proceso estadoNuevo);
bool ordenEstimacion(void* a, void* b);
void agregarReadySegunAlgoritmo(t_proceso* proceso);
void removerDeCola(t_proceso* proceso);
void pasarSuspReady(t_proceso* proceso);

#endif /* _T_PROCESO_H */