#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/logger.h> 
#include <utils/config.h>
#include <threads.h>
#include "config_cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <readline/readline.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <utils/pcb.h>
#include <utils/paquete.h>

sem_t sem_esperar_pcb;

pcb* PCB;

void inicializar_semaforo();
