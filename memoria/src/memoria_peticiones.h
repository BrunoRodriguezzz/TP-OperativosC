#ifndef MEMPET_H_
#define MEMPET_H_

#include "main.h"

int server_escuchar(int server_socket);
void* procesar_conexion(void* arg);
void procesar_solicitud_memoria(int cliente_fd);
void inicializar_semaforo(int param_inicializador);

extern sem_t sem_lectura_archivo;

#endif