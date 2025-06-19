#ifndef CONEXIONES_KERNEL_H_
#define CONEXIONES_KERNEL_H_

#include <pthread.h>
#include <utils/conexiones.h>
#include <utils/paquetes.h>
#include <commons/collections/dictionary.h>
#include <utils/config.h>
#include <configKernel.h>
#include <commons/collections/queue.h>
#include <t_proceso.h>



typedef struct { // Esto va a ser útil para saber si la CPU está ocupada o no. Lo uso SOLO para el dispatch.
    int conexion;
    bool libre;
    int pidEjecutando; // PID del proceso que está ejecutando
    char* identificador; // Identificador de la CPU --> Sirve para después a través de este struct encontrar la conexión interrupt.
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
void iniciarConexionesKernel();
void* recibirConexionesDispatch(void* arg);
void* recibirConexionesInterrupt(void* arg);
void* recibirConexionesIO(void* arg);
void cerrarConexionesKernel();
bool solicitarEspacioMemoria(int tamanio);
int crearConexionMemoria();
void inicializarKernel();

#endif /* CONEXIONES_KERNEL_H_ */
