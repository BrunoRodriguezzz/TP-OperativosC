#ifndef CONEXIONES_KERNEL_H_
#define CONEXIONES_KERNEL_H_

#include <utilsKernel/semaforos.h>
#include <utilsKernel/t_proceso.h>
#include <utilsKernel/configKernel.h>
#include <utilsKernel/conexionesKernel.h>
#include <utils/conexiones.h>
#include <utils/paquetes.h>
#include <commons/collections/dictionary.h>
#include <pthread.h>
#include <manejoIO.h>

void iniciarConexionesKernel();
void* recibirConexionesDispatch(void* arg);
void* recibirConexionesInterrupt(void* arg);
void* recibirConexionesIO(void* arg);
void cerrarConexionesKernel();
void inicializarKernel();

#endif /* CONEXIONES_KERNEL_H_ */
