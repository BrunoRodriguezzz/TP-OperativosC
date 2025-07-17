#include "configKernel.h"
// Ahora también incluye el loggerKernel :D

t_config_kernel* configKernel;
t_log* loggerKernel;

void iniciar_config_kernel() {
    configKernel = malloc(sizeof(t_config_kernel)); // Asumo que es global
    t_config* config = config_create(CONFIG_KERNEL_PATH);

    configKernel->ip_memoria = strdup(config_get_string_value(config, "IP_MEMORIA"));
    configKernel->puerto_memoria = strdup(config_get_string_value(config, "PUERTO_MEMORIA"));
    configKernel->puerto_escucha_dispatch = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH"));
    configKernel->puerto_escucha_interrupt = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT"));
    configKernel->puerto_escucha_io = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_IO"));
    configKernel->algoritmo_corto_plazo = strdup(config_get_string_value(config, "ALGORITMO_CORTO_PLAZO"));
    configKernel->algoritmo_ingreso_a_ready = strdup(config_get_string_value(config, "ALGORITMO_INGRESO_A_READY"));
    configKernel->log_level = strdup(config_get_string_value(config, "LOG_LEVEL"));

    // Valores que son Int

    configKernel->alfa = config_get_double_value(config, "ALFA");
    configKernel->tiempo_suspension = config_get_int_value(config, "TIEMPO_SUSPENSION") * 1000; // Convertir a milisegundos
    configKernel->estimacionInicial = config_get_int_value(config, "ESTIMACION_INICIAL");

    config_destroy(config);

    loggerKernel = log_create("kernel.log", "Kernel", 1, log_level_from_string(configKernel->log_level));
}

void liberar_config_kernel()
{
    free(configKernel->ip_memoria);
    free(configKernel->puerto_memoria);
    free(configKernel->puerto_escucha_dispatch);
    free(configKernel->puerto_escucha_interrupt);
    free(configKernel->puerto_escucha_io);
    free(configKernel->algoritmo_corto_plazo);
    free(configKernel->algoritmo_ingreso_a_ready);
    free(configKernel->log_level);
    free(configKernel);

    log_destroy(loggerKernel);
}
