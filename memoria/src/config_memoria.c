#include "config_memoria.h"
#include "globales_memoria.h"


void inicializar_config(char* pathConfigMEM)
{
	t_config* nuevo_config = config_create(pathConfigMEM);

    config_memoria = malloc(sizeof(t_config_memoria));
    config_memoria->puerto_escucha = strdup (config_get_string_value(nuevo_config, "PUERTO_ESCUCHA"));
    config_memoria->tam_memoria =  atoi(config_get_string_value(nuevo_config, "TAM_MEMORIA"));
    config_memoria->tam_pagina = atoi(config_get_string_value(nuevo_config, "TAM_PAGINA"));
    config_memoria->path_instrucciones = strdup (config_get_string_value(nuevo_config, "PATH_INSTRUCCIONES"));
    config_memoria->retardo_respuesta = atoi(config_get_string_value(nuevo_config, "RETARDO_MEMORIA"));

    config_destroy(nuevo_config);
}