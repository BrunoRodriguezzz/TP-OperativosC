#include "config_memoria.h"
#include "globales_memoria.h"


void inicializar_config(char* pathConfigMEM)
{
	t_config* nuevo_config = config_create(pathConfigMEM);

    config_memoria = malloc(sizeof(t_config_memoria));
    config_memoria->puerto_escucha = strdup (config_get_string_value(nuevo_config, "PUERTO_ESCUCHA"));
    config_memoria->path_swap = strdup(config_get_string_value(nuevo_config, "PATH_SWAPFILE"));
    config_memoria->log_level = strdup(config_get_string_value(nuevo_config, "LOG_LEVEL"));
    config_memoria->dump_path = strdup(config_get_string_value(nuevo_config, "DUMP_PATH"));
    config_memoria->path_instrucciones = strdup(config_get_string_value(nuevo_config, "PATH_INSTRUCCIONES"));
    
    config_memoria->tam_memoria = config_get_int_value(nuevo_config, "TAM_MEMORIA");
    config_memoria->tam_pagina = config_get_int_value(nuevo_config, "TAM_PAGINA");
    config_memoria->entradas_por_tabla = config_get_int_value(nuevo_config, "ENTRADAS_POR_TABLA");
    config_memoria->cant_niveles = config_get_int_value(nuevo_config, "CANTIDAD_NIVELES");
    config_memoria->retardo_memoria = config_get_int_value(nuevo_config, "RETARDO_MEMORIA") * 1000; // Convertir a milisegundos
    config_memoria->retardo_swap = config_get_int_value(nuevo_config, "RETARDO_SWAP") * 1000; // Convertir a milisegundos
    
    config_destroy(nuevo_config);
}

void destruir_config() {
    free(config_memoria->puerto_escucha);
    free(config_memoria->path_swap);
    free(config_memoria->log_level);
    free(config_memoria->dump_path);
    free(config_memoria->path_instrucciones);
    free(config_memoria); 
}