#ifndef ENVIOS_H_
#define ENVIOS_H_

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <string.h>
#include "pcb.h"
#include "paquetes.h"
#include "conexiones.h"
#include "logger.h"

//void envio_string(char* mensaje, int socket_cliente);
//void envio_int(int valor, int socket_cliente);
void enviar_mensaje(char* mensaje, int socket_cliente);
void recibir_mensaje(int socket_cliente);
int recibir_operacion(int socket_cliente);
int enviar_identificador_a_kernel(char* id, int socket);
void enviarPCB_a_memoria(pcb* pcb_resultado, int socket_memoria);

#endif