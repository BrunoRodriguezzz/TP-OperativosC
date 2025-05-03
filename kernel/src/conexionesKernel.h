#ifndef CONEXIONES_KERNEL_H_
#define CONEXIONES_KERNEL_H_

#include <pthread.h>
#include <utils/conexiones.h>
#include <utils/paquetes.h>
#include <commons/collections/dictionary.h>
#include <utils/config.h>
#include <configKernel.h>
#include <commons/collections/queue.h>

typedef struct { // Esto va a ser útil para saber si la CPU está ocupada o no. Lo uso SOLO para el dispatch.
    int conexion;
    bool libre;
    int pidEjecutando; // PID del proceso que está ejecutando
} t_conexionCPU;

// Conexiones Cliente, son los que se conectan al kernel
extern t_dictionary* conexionesCPUDispatch;
extern t_dictionary* conexionesCPUInterrupt;
extern t_dictionary* conexionesIO;
extern t_dictionary* colasDeIO;

// Conexiones Servidor, son los que escucha el kernel (constantes)
extern int server_fd_dispatch;
extern int server_fd_interrupt;
extern int server_fd_io;

int server_handshake(int socket_cliente, char** identificador);
void iniciarConexionesKernel();
void recibirConexionesDispatch();
void recibirConexionesInterrupt();
void recibirConexionesIO();
// void* atenderIO(void* arg);
void cerrarConexionesKernel();
bool solicitarEspacioMemoria(int tamanio);
int crearConexionMemoria();

#endif /* CONEXIONES_KERNEL_H_ */