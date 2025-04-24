#ifndef UTILSM_H_
#define UTILSM_H_

#include <commons/log.h>
#include <commons/config.h>
#include <semaphore.h>
#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>

void* procesar_conexion(void* server_fd);
int server_escuchar(int server_socket);
void inicializar_semaforo();

#endif