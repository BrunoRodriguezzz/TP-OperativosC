#ifndef IO_MANAGER_H
#define IO_MANAGER_H

#include <stdbool.h>               // <-- para que 'bool' exista
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include "t_proceso.h"             // <-- para que 't_proceso' exista
#include <utils/pedidosIO.h>       // crear_pedido_io, enviar_pedido_io, recibir_pedido_io
#include <utils/logger.h>          // log_error, log_debug
#include <stdlib.h>
#include <string.h>
#include <unistd.h>                // close(), usleep()

// Cada instancia física de un dispositivo I/O
typedef struct {
    int     fd;         // Socket hacia la instancia de I/O
    bool    ocupado;    // Indica si la instancia está atendiendo un proceso
} t_instancia_io;

// Dispositivo lógico con sus instancias y cola de procesos bloqueados
typedef struct {
    t_list*  instancias;      // Lista de t_instancia_io*
    t_queue* cola_bloqueados; // Procesos en espera de esta I/O
} t_dispositivo_io;

// Mapa global: identificador I/O -> t_dispositivo_io*
extern t_dictionary* dispositivosIO;

// Inicializa el manejador de I/O (debe llamarse al arrancar el Kernel)
void iniciar_manejoIo(void);

// Registra una nueva conexión / instancia de I/O
// fd_io: descriptor de socket, id_io: identificador del dispositivo
void registrarInstanciaIo(int fd_io, const char* id_io);

// Maneja la syscall IO desde la CPU: bloquea el proceso y despacha si hay instancia libre
// proceso: proceso que invoca la syscall
// id_io: identificador de la I/O
// tiempo_ms: duración de la operación en milisegundos
void manejarSyscallIo(t_proceso* proceso, const char* id_io, int tiempo_ms);

// Función que atiende en segundo plano las respuestas de una instancia I/O
// arg debe ser un t_instancia_io*
void* atenderInstanciaIo(void* arg);

#endif // IO_MANAGER_H