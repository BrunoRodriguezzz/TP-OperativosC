#ifndef PLANIFICADOR_HELPERS_H_
#define PLANIFICADOR_HELPERS_H_

#include <utilsKernel/semaforos.h>
#include <utilsKernel/configKernel.h>
#include <utilsKernel/t_proceso.h>
#include <commons/collections/queue.h>

extern int temporizadorID; // Variable global para asignar IDs únicos a los temporizadores

typedef struct {
    t_proceso* nuevoProceso;
    t_proceso* candidatoDesalojo;
} t_datos_desalojo;

typedef struct {
    t_proceso* proceso;
    int idTemporizador;
}t_datos_temporizador; // Los datos que se le pasan al hilo del temporizador.

// Procesos
t_proceso* conseguirProcesoPorPIDEstado(int pid, char* estado);

// CPU dispatch
t_conexionCPU* encontrarCPULibre(void);
t_conexionCPU* encontrarCpuPorPid(int PID);

// Ráfagas / estimaciones
t_proceso* buscarIndiceConMayorEstimacion(t_list* colaExec);
int64_t calcularEstimacionRestante(t_proceso* p);
void  actualizarEstimacion(t_proceso* p);
void* maximoEstimacion(void* p1, void* p2);

// Comunicación con CPU
void enviarProcesoACPU(t_proceso* p);
void enviarProcesoCpuEspecifica(t_proceso* proceso, t_conexionCPU* conexionCPU);
void* atenderCPU(void* arg);
bool estaLibre(void* conexionCPU);
void enviarInterruptCPU(t_conexionCPU* cpu, op_code motivo);

// Bloqueo / desbloqueo
void bloquearProceso(t_proceso* p, t_conexionCPU* cpu);
void desbloquearProceso(t_proceso* p);
void iniciarTemporizador(void* arg);

// Memoria
bool pedirDumpMemoria(int pid);
void solicitarSWAP(t_proceso* proceso);
bool solicitarSwapOut(t_proceso* proceso);

// Auxiliares
pthread_mutex_t* obtenerMutexPorEstado(char* estado);
void* desalojar(void* arg);
void realizarDesalojo(t_proceso* candidatoDesalojo, t_proceso* nuevoProceso);
t_datos_temporizador* crearDatosTemporizador(t_proceso* p, int t);

// Declaracion de IO --> rompe la inclusión circular
void manejarSyscallIo(t_proceso* proceso, const char* id_io, int tiempo_ms, int socket_cpu);

#endif /* PLANIFICADOR_HELPERS_H_ */