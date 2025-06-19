#ifndef PLANIFICADOR_HELPERS_H_
#define PLANIFICADOR_HELPERS_H_

#include "conexionesKernel.h"
#include <configKernel.h>
#include <semaforos.h>
#include <t_proceso.h>
#include <commons/collections/queue.h>
#include "manejoIO.h"

// Procesos
t_proceso* conseguirProcesoPorPID(int pid);

// CPU dispatch
t_conexionCPU* encontrarCPULibre(void);
t_conexionCPU* encontrarCpuPorPid(int PID);

// Ráfagas / estimaciones
int   buscarIndiceConMayorEstimacion(t_list* colaExec);
int64_t calcularEstimacionRestante(t_proceso* p);
void  actualizarEstimacion(t_proceso* p);

// Comunicación con CPU
void enviarProcesoACPU(t_proceso* p);
void* atenderCPU(void* arg);
void enviarInterruptCPU(t_conexionCPU* cpu, int motivo);
bool estaLibre(void* conexionCPU);
void enviarInterruptCPU(t_conexionCPU* cpu, int motivo);

// Bloqueo / desbloqueo
void bloquearProceso(t_proceso* p);
void desbloquearProceso(t_proceso* p);
void iniciarTemporizador(void* arg);

// Memoria
bool pedirDumpMemoria(int pid);

#endif /* PLANIFICADOR_HELPERS_H_ */