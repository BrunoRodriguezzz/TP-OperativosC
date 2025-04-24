#ifndef _CONEXIONESIO_H_
#define _CONEXIONESIO_H_
#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <configIO.h>
#include <utils/pedidosIO.h>

extern int socketKernel;

void iniciar_conexiones_io(char* identidicador);
int realizarHandshake(char* identificador);
void esperarPeticionesKernel();

#endif /* _CONEXIONESIO_H_ */