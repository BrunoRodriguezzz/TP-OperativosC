#ifndef _PLANIFICADORCP_H
#define _PLANIFICADORCP_H

#include <configKernel.h>
#include <semaforos.h>
#include <t_proceso.h>
#include <conexionesKernel.h>
#include <commons/collections/queue.h>

void enviarProcesoACPU(t_proceso* proceso);
void planificarSinDesalojo();
void* planificadorCortoPlazo();
void planificarConDesalojo();
int64_t calcularEstimacionRestante(t_proceso* proceso);
int buscarIndiceConMayorEstimacion(t_list* colaExec);
t_conexionCPU* encontrarCPULibre();
t_proceso* conseguirProcesoPorPID(int pid);
bool estaLibre(void* conexionCPU);
void actualizarEstimacion(t_proceso* proceso);
void* atenderCPU(void* arg);
bool pedirDumpMemoria(int pid);
void* atenderIO(void* arg);
void destruirIO(void* io);
void desbloquearProceso(t_proceso* proceso);
void bloquearProceso(t_proceso* proceso);
void iniciarTemporizador(void* arg);
t_conexionCPU* encontrarCpuPorPid(int PID);
void enviarInterruptCPU(t_conexionCPU* cpu, int motivo);
void solicitarSWAP(t_proceso* proceso);

#endif /* _PLANIFICADORCP_H */