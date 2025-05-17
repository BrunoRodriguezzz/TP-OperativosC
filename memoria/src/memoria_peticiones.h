#ifndef MEMPET_H_
#define MEMPET_H_

#include "main.h"
#include "memoria_instrucciones.h"

int server_escuchar(int server_socket);
void* procesar_conexion(void* arg);
int procesar_solicitud_memoria(int cliente_fd);
void inicializar_semaforo(sem_t sem, int param_inicializador);
void enviar_respuesta_a_kernel(int cliente_fd, int rta);
#endif