#ifndef IO_MANAGER_H
#define IO_MANAGER_H

#include <utilsKernel/t_proceso.h>
#include <utilsKernel/conexionesKernel.h>       
#include <utils/pedidosIO.h>    
#include <utils/logger.h>
#include <utils/paquetes.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <stdbool.h>

#include <helpersPlanificacion.h>

typedef struct {
    char * id_io;
    t_list*  instancias;      // Lista de t_instancia_io*
    t_queue* cola_bloqueados; // Procesos en espera de esta I/O
    pthread_mutex_t mutexColaBloqueados; // Es el mutex que protege la cola de bloqueados de este dispositivo
    pthread_mutex_t mutexInstancias; // Mutex para proteger el acceso a las instancias
} t_dispositivo_io;

typedef struct {
    int     fd;         // Socket hacia la instancia de I/O
    bool    ocupado;    // Indica si la instancia está atendiendo un proceso
    int pid_actual;
    t_dispositivo_io* dispositivo;
} t_instancia_io;

extern t_dictionary* dispositivosIO;

void iniciar_manejoIo(void);
void registrarInstanciaIo(int fd_io, const char* id_io);
void* atenderInstanciaIo(void* arg);
void manejarSyscallIo(t_proceso* proceso, const char* id_io, int tiempo_ms, int socket_cpu);
t_instancia_io* buscar_instancia_libre(t_dispositivo_io* dev);
void free_dispositivo_io(void* v);
t_proceso* buscarProcesoIO(int pid);

#endif // IO_MANAGER_H