#include "config_cpu.h"

t_config* config_cpu;
char* ip_memoria;
char* puerto_memoria;
char* ip_kernel;
char* puerto_dispatch;
char* puerto_interrupt;
t_log_level log_level;

void levantar_configuracion(char* path_config, char* log_file_name) {
    config_cpu = iniciar_config(path_config);

    // Inicializar datos de memoria
    ip_memoria = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config_cpu, "PUERTO_MEMORIA");

    // Inicializar datos del kernel
    ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    puerto_dispatch = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");
    puerto_interrupt = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Inicializar configuración de TLB
    entradas_tlb = config_get_int_value(config_cpu, "ENTRADAS_TLB");
    algoritmo_tlb = strdup(config_get_string_value(config_cpu, "REEMPLAZO_TLB"));
    //tlb = calloc(entradas_tlb, sizeof(entrada_tlb)); // calloc no solo reserva memoria, sino que también la inicializa en cero, por eso no haace falta hacer tlb[i].valido = false; en todas las entradas

    // Validaciones: (no se si hacen falta)
    if (entradas_tlb < 0) {
        log_error(logger, "La cantidad de entradas de la TLB no puede ser negativa");
        exit(EXIT_FAILURE);
    }

    if (entradas_tlb > 0 && strcmp(algoritmo_tlb, "LRU") != 0 && strcmp(algoritmo_tlb, "FIFO") != 0) {
        log_error(logger, "Algoritmo de reemplazo TLB inválido: %s. Debe ser FIFO o LRU", algoritmo_tlb);
        exit(EXIT_FAILURE);
    }

    if (entradas_tlb > 0) {
        tlb = calloc(entradas_tlb, sizeof(entrada_tlb)); // calloc no solo reserva memoria, sino que también la inicializa en cero, por eso no haace falta hacer tlb[i].valido = false; en todas las entradas
    } else {
        tlb = NULL; // NULL porque pintó
    }

    // Inicializar configuración de caché
    entradas_cache = config_get_int_value(config_cpu, "ENTRADAS_CACHE");
    reemplazo_cache = config_get_string_value(config_cpu, "REEMPLAZO_CACHE");
    retardo_cache = config_get_int_value(config_cpu, "RETARDO_CACHE");
    t_log_level log_level = log_level_from_string(config_get_string_value(config_cpu, "LOG_LEVEL"));

    logger = log_create(log_file_name, "CPU", true, log_level);

    if (entradas_cache > 0) {
        inicializar_cache();
    } else {
        cache = NULL;
    }

    // Inicializar nivel de log
    
}
