#ifndef MAINMEM_H_
#define MAINMEM_H_

#include "config_memoria.h"
#include <commons/log.h>
#include "globales_memoria.h"
#include <utils/conexiones.h>
#include "memoria_peticiones.h"

void inicializar_config(char* pathConfigMEM);
int server_escuchar();

#endif