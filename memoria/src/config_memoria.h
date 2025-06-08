#ifndef CONFIGMEM_H_
#define CONFIGMEM_H_

//#include "main.h"
#include <commons/config.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* puerto_escucha;
    int tam_memoria;
    int tam_pagina;
    int entradas_por_tabla;
    int cant_niveles;
    int retardo_memoria;
    char* path_swap;
    int retardo_swap;
    char* log_level;
    char* dump_path;
    char* path_instrucciones;
} t_config_memoria;

void inicializar_config(char* pathConfigMEM);
void destruir_config();

#endif