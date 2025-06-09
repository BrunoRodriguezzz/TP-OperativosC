#ifndef INSTRUCT_CPU_H_
#define INSTRUCT_CPU_H_

#include <utils/pcb.h>
#include "main.h"

void pedir_instruccion_memoria(int conexion_memoria);
char* recibir_instruccion(int socket_memoria);

#endif