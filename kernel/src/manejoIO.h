#ifndef IO_MANAGER_H
#define IO_MANAGER_H

#include <planificadorCP.h>
#include <stdbool.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include "t_proceso.h"
#include <utils/pedidosIO.h>    // crear_pedido_io, enviar_pedido_io, recibir_pedido_io
#include <utils/logger.h>       // log_error, log_debug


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
void manejarSyscallIo(t_proceso* proceso, const char* id_io, int tiempo_ms);
void* atenderInstanciaIo(void* arg);

#endif // IO_MANAGER_H