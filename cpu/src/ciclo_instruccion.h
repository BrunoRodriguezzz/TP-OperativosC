#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>
#include <utils/pcb.h>
#include "comunicaciones_cpu.h"

typedef struct {
    char* opcode;
    char* parametros[];
} t_tipo_instruccion;

void ciclo_instruccion(int conexion_memoria);
t_list* fetch(int conexion_memoria);
void ejecutar_instruccion(t_list* instruccion);