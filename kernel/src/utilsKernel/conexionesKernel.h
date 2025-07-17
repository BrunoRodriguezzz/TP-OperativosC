#ifndef _CONEXIONES_KERNEL_H_
#define _CONEXIONES_KERNEL_H_

#include <utils/config.h>
#include <utilsKernel/semaforos.h>
#include <utilsKernel/configKernel.h>
#include <utils/conexiones.h>
#include <utils/paquetes.h>
#include <pthread.h>
#include <commons/collections/dictionary.h>

typedef struct { // Esto va a ser útil para saber si la CPU está ocupada o no. Lo uso SOLO para el dispatch.
    int conexion;
    bool libre;
    int pidEjecutando; // PID del proceso que está ejecutando
    char* identificador; // Identificador de la CPU --> Sirve para después a través de este struct encontrar la conexión interrupt.
    sem_t semaforo; // Se usa para cuando hay desalojo no haya dos AtenderCPU al mismo tiempo.
} t_conexionCPU;

// Conexiones Cliente, son los que se conectan al kernel
extern t_dictionary* conexionesCPUDispatch;
extern t_dictionary* conexionesCPUInterrupt;
extern t_dictionary* conexionesIO; // Diccionario de dispositivos I/O (manejado por manejoIo)

// Conexiones Servidor, son los que escucha el kernel (constantes)
extern int server_fd_dispatch;
extern int server_fd_interrupt;
extern int server_fd_io;

int handshakeKernel(int socket_cliente, char** identificador);
bool solicitarEspacioMemoria(int tamanio);
int crearConexionMemoria();
char* handshakeKernelCPU(int socket_cliente);
t_conexionCPU* crearConexionCPU(int cliente_fd, char* identificador);

#endif /* _CONEXIONES_KERNEL_H_ */