#ifndef CONFIGMEM_H_
#define CONFIGMEM_H_

//#include "main.h"
#include <commons/config.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct 
{
    char* puerto_escucha;
    int tam_memoria;
    int tam_pagina;
    char* path_instrucciones;
    int retardo_respuesta;

} t_config_memoria;

void inicializar_config(char* pathConfigMEM);

#endif