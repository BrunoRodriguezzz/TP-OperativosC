#ifndef IO_MANAGER_H
#define IO_MANAGER_H

#include <utilsKernel/t_proceso.h>
#include <utilsKernel/conexionesKernel.h>       
#include <utils/pedidosIO.h>    
#include <utils/logger.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <stdbool.h>
#include <helpersPlanificacion.h>

typedef struct {
    int     fd;         // Socket hacia la instancia de I/O
    bool    ocupado;    // Indica si la instancia está atendiendo un proceso
} t_instancia_io;

typedef struct {
    t_list*  instancias;      // Lista de t_instancia_io*
    t_queue* cola_bloqueados; // Procesos en espera de esta I/O
} t_dispositivo_io;

extern t_dictionary* dispositivosIO;

void iniciar_manejoIo(void);
void registrarInstanciaIo(int fd_io, const char* id_io);
void* atenderInstanciaIo(void* arg);

#endif // IO_MANAGER_H