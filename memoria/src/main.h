#ifndef MAINMEM_H_
#define MAINMEM_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <commons/log.h>
#include <commons/config.h>
#include <semaphore.h>
#include <utils/pcb.h>
#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>
#include <commons/collections/queue.h>
#include <commons/string.h>
#include "memoria_peticiones.h"
#include "globales_memoria.h"
#include "config_memoria.h"

void inicializar_config(char* pathConfigMEM);
int server_escuchar();

#endif