#include "configKernel.h"

t_config_kernel* configKernel;

void iniciar_config_kernel()
{
    t_config_kernel* configKernel = malloc(sizeof(t_config_kernel));
    t_config* config = config_create(CONFIG_KERNEL_PATH);

    nuevo_config->ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    nuevo_config->puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    nuevo_config->puerto_escucha_dispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    nuevo_config->puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    nuevo_config->puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
    nuevo_config->algoritmo_corto_plazo = config_get_string_value(config, "ALGORITMO_CORTO_PLAZO");
    nuevo_config->algoritmo_ingreso_a_ready = config_get_string_value(config, "ALGORITMO_INGRESO_A_READY");
    nuevo_config->alfa = config_get_string_value(config, "ALFA");
    nuevo_config->tiempo_suspension = config_get_string_value(config, "TIEMPO_SUSPENSION");
    nuevo_config->log_level = config_get_string_value(config, "LOG_LEVEL");
}

void liberar_config_kernel(t_config_kernel* configKernel)
{
    free(configKernel->ip_memoria);
    free(configKernel->puerto_memoria);
    free(configKernel->puerto_escucha_dispatch);
    free(configKernel->puerto_escucha_interrupt);
    free(configKernel->puerto_escucha_io);
    free(configKernel->algoritmo_corto_plazo);
    free(configKernel->algoritmo_ingreso_a_ready);
    free(configKernel->alfa);
    free(configKernel->tiempo_suspension);
    free(configKernel->log_level);
    free(configKernel);
}