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
#include <planificadorCP.h>

typedef struct { // Esto va a ser útil para saber si la CPU está ocupada o no. Lo uso SOLO para el dispatch.
    int conexion;
    bool libre;
    int pidEjecutando; // PID del proceso que está ejecutando
} t_conexionCPU;

// Conexiones Cliente, son los que se conectan al kernel
extern t_dictionary* conexionesCPUDispatch;
extern t_dictionary* conexionesCPUInterrupt;
extern t_dictionary* conexionesIO; // Tiene una lista de conexiones asociadas a un Identificador.
extern t_dictionary* colasDeIO; // Tiene cada una de las colas pertenecientes a una IO asociadas a un Identificador. (1 por Identificador)

// Conexiones Servidor, son los que escucha el kernel (constantes)
extern int server_fd_dispatch;
extern int server_fd_interrupt;
extern int server_fd_io;

// Conexiones IO

typedef struct {
    int socket; // La conexion al IO
    bool libre; // El estado (asi despues podemos encontrar las que esten libres)
    int pidEjecutando; // PID del proceso que está ejecutando
} t_conexionIO;

int handshakeKernel(int socket_cliente, char** identificador);
void iniciarConexionesKernel();
void recibirConexionesDispatch();
void recibirConexionesInterrupt();
void recibirConexionesIO();
// void* atenderIO(void* arg);
void cerrarConexionesKernel();
bool solicitarEspacioMemoria(int tamanio);
int crearConexionMemoria();
t_conexionIO* crearConexionIO(int cliente_fd);
void inicializarKernel();

#endif /* CONEXIONES_KERNEL_H_ */