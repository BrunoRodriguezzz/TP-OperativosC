#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>
#include <utils/pcb.h>
#include "comunicaciones_cpu.h"
#include "main.h"

typedef struct {
    char* opcode;
    char* parametros[];
} t_tipo_instruccion;

typedef enum {
    NOOP,
    WRITE,
    READ,
    GOTO,
    IO,
    INIT_PROC,
    DUMP_MEMORY,
    EXIT  
} tipo_opcode;

void ciclo_instruccion(int conexion_memoria);
t_list* fetch(int conexion_memoria);
void ejecutar_instruccion(t_list* instruccion);
t_tipo_instruccion parsearListaDeInstruccion(t_list* instruccion);
void ejecutar_noop();
void ejecutar_goto(t_list* instruccion);
void ejecutar_io(t_list* instruccion);