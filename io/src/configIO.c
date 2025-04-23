#include "configIO.h"

t_config_io* configIO;

void iniciar_config_io() {
    configIO = malloc(sizeof(t_config_io)); // Asumo que es global
    t_config* config = config_create(CONFIG_IO_PATH);

    configIO->ipKernel = strdup(config_get_string_value(config, "IP_KERNEL"));
    configIO->puertoKernel = strdup(config_get_string_value(config, "PUERTO_KERNEL"));
    configIO->logLevel = strdup(config_get_string_value(config, "LOG_LEVEL"));
    
    config_destroy(config);
}

void liberar_config_io() {
    free(configIO->ipKernel);
    free(configIO->puertoKernel);
    free(configIO->logLevel);
    free(configIO);  
}