#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>

typedef enum
{
	MENSAJE,
	PAQUETE
}op_code;

int crearConexionCliente(char* ip, char* puerto);
int crearConexionServidor(char* puerto);
int esperarCliente(int socket_servidor);
// int iniciar_servidor(void);
void liberar_conexion(int socket_cliente);

#endif /* CONEXIONES_H_ */