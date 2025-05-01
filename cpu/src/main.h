#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>

sem_t sem_esperar_pcb;
pcb* PCB;

void inicializar_semaforo();
