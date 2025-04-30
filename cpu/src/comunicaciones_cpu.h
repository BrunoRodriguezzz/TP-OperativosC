#ifndef INSTRUCT_CPU_H_
#define INSTRUCT_CPU_H_

#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>
#include <utils/pcb.h>
#include "main.h"

void pedir_instruccion_memoria(int conexion_memoria, pcb* pcb_resultado);
t_list* recibir_instruccion(int socket_memoria);

#endif