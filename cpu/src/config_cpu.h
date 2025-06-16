#ifndef CPU_CONFIG_H
#define CPU_CONFIG_H

#include <commons/config.h>
#include "main.h"
#include "tlb.h"

extern t_config* config_cpu;
extern char* ip_memoria;
extern char* puerto_memoria;
extern char* ip_kernel;
extern char* puerto_dispatch;
extern char* puerto_interrupt;

extern int entradas_tlb;
extern char* algoritmo_tlb;

extern int entradas_cache;
extern char* reemplazo_cache;
extern int retardo_cache;

extern char* log_level;

void levantar_configuracion(char* path_config);

#endif
