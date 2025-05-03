#include "config_cpu.h"

t_config* config_cpu;
char* ip_memoria;
char* puerto_memoria;
char* ip_kernel;
char* puerto_dispatch;
char* puerto_interrupt;

void levantar_configuracion(char* path_config) {
    config_cpu = iniciar_config(path_config);

    ip_memoria = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config_cpu, "PUERTO_MEMORIA");

    ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    puerto_dispatch = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");
    puerto_interrupt = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");
}
