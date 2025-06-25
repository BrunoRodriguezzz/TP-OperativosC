#ifndef _CONEXIONESIO_H_
#define _CONEXIONESIO_H_
#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <configIO.h>
#include <utils/pedidosIO.h>
#include <stddef.h>     
#include <stdlib.h>      
#include <string.h>      
#include <unistd.h>      
#include <sys/socket.h> 
    



extern int socketKernel;

void iniciar_conexiones_io(char* identificador);
int realizarHandshake(char* identificador);
void esperarPeticionesKernel();

#endif /* _CONEXIONESIO_H_ */