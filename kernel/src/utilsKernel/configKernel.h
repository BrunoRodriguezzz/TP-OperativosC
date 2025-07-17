#ifndef CONFIGURACION_KERNEL_H_
#define CONFIGURACION_KERNEL_H_

#include <utils/config.h>
#include <commons/string.h>
#include <commons/log.h>
#include <stdlib.h>
#include <string.h>

#define CONFIG_KERNEL_PATH "kernel.config"

typedef struct {
    char* ip_memoria;   // IP_MEMORIA=127.0.0.1
    char* puerto_memoria;   // PUERTO_MEMORIA=8002
    char* puerto_escucha_dispatch;  // PUERTO_ESCUCHA_DISPATCH=8001
    char* puerto_escucha_interrupt; // PUERTO_ESCUCHA_INTERRUPT=8004
    char* puerto_escucha_io;    // PUERTO_ESCUCHA_IO=8003
    char* algoritmo_corto_plazo;    // ALGORITMO_CORTO_PLAZO=FIFO
    char* algoritmo_ingreso_a_ready;    // ALGORITMO_INGRESO_A_READY=PMCP
    double alfa;   // ALFA=0.5
    int tiempo_suspension;    // TIEMPO_SUSPENSION=4500
    char* log_level;    // LOG_LEVEL=TRACE
    int estimacionInicial; // ESTIMACION_INICIAL=10000
} t_config_kernel;

// Config del Kernel Global
extern t_config_kernel* configKernel;
extern t_log* loggerKernel;

void iniciar_config_kernel();
void liberar_config_kernel();

#endif /* CONFIGURACION_KERNEL_H_ */