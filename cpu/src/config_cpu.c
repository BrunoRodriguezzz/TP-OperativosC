#include "config_cpu.h"

t_config* config_cpu;
char* ip_memoria;
char* puerto_memoria;
char* ip_kernel;
char* puerto_dispatch;
char* puerto_interrupt;

void levantar_configuracion(char* path_config) {
    config_cpu = iniciar_config(path_config);

    // Inicializar datos de memoria
    ip_memoria = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config_cpu, "PUERTO_MEMORIA");

    // Inicializar datos del kernel
    ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    puerto_dispatch = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");
    puerto_interrupt = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Inicializar configuración de TLB
    int entradas_tlb = config_get_int_value(config_cpu, "ENTRADAS_TLB");
    char* algoritmo_tlb = strdup(config_get_string_value(config_cpu, "REEMPLAZO_TLB"));
    tlb = calloc(entradas_tlb, sizeof(entrada_tlb));

    // Inicializar configuración de caché
    int entradas_cache = config_get_int_value(config_cpu, "ENTRADAS_CACHE");
    char* reemplazo_cache = config_get_string_value(config_cpu, "REEMPLAZO_CACHE");
    int retardo_cache = config_get_int_value(config_cpu, "RETARDO_CACHE");

    // Inicializar nivel de log
    char* log_level = config_get_string_value(config_cpu, "LOG_LEVEL");
}
