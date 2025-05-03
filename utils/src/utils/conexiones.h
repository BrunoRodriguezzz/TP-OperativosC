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
#include<pthread.h>
#include<utils/config.h>
#include <utils/logger.h>
#include <utils/paquetes.h>
#include <utils/envios.h>

int crearConexionCliente(char* ip, char* puerto);
int crearConexionServidor(char* puerto);
void* crearConexionServidorHilo(void* puerto);
int esperarCliente(int socket_servidor);
// int iniciar_servidor(void);
void liberar_conexion(int socket_cliente);
void terminar_programa(int conexion, t_log* logger, t_config* config);
bool client_handshake(int fd_conexion);
bool server_handshake(int fd_conexion);

#endif /* CONEXIONES_H_ */