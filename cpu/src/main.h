#include <stdio.h>
#include <stdlib.h>
#include <globales_cpu.h>
#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>
#include "config_cpu.h"
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <readline/readline.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <utils/pcb.h>
#include <utils/paquetes.h>

void conectar_con_kernel_dispatch(void* id_cpu);
void conectar_con_kernel_interrupt(void* id_cpu);
void conectar_con_memoria();
int traducir_a_fisica(int pid, int direccion_logica);