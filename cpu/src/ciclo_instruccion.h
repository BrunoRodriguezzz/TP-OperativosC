#ifndef CICLOINST_CPU_H_
#define CICLOINST_CPU_H_

#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>
#include <utils/pcb.h>
#include "comunicaciones_cpu.h"
#include "main.h"
#include <utils/paquetes.h>
#include "conexiones_cpu.h"
#include "mmu.h"

typedef enum {
    NOOP,
    WRITE,
    READ,
    GOTO,
   opcode_IO,
   opcode_INIT_PROC,
   opcode_DUMP_MEMORY,
   opcode_EXIT  
} tipo_opcode;

typedef struct{
    tipo_opcode opcode; 
    char** parametros; //lista dinamica, depende de la cant de parametros
    bool requiere_traduccion; // si la instruccion requiere traduccion fisica (MMU)
    int num_parametros;
} t_instruccion;

char* fetch();
t_instruccion* decode(char* instruccion);
void execute(t_instruccion* instruccion);
bool esBloquente(t_instruccion* instruccion);
void ejecutar_instruccion(t_list* instruccion);
tipo_opcode obtener_opcode(char* nombre);
void ejecutar_noop();
void ejecutar_goto(t_instruccion* instruccion);
void ejecutar_io(t_instruccion* instruccion);
void enviar_instruccion_exit_a_kernel();
void ejecutar_exit(t_instruccion* instruccion);
void enviar_instruccion_dump_memory_a_kernel();
void ejecutar_dump_memory(t_instruccion* instruccion);
void enviar_instruccion_init_proc_a_kernel(char* archivo, int tamanio);
void ejecutar_init_proc(t_instruccion* instruccion);
int enviar_instruccion_io_a_kernel(char* dispositivo, int tiempo);
void devolver_proceso_a_kernel();
bool requiere_traduccion(tipo_opcode opcode);
void escribir_en_memoria(int pid, int dir_fisica, char* dato, int tam);
char* leer_de_memoria(int pid, int dir_fisica, int tamanio);
void ejecutar_write(t_instruccion* instruccion);
void ejecutar_read(t_instruccion* instruccion);
void limpiar_proceso_actual();
void destruir_instruccion(t_instruccion* instruccion);
void escribir_en_memoria_paginas_modificadas_de_cache(int pid);

#endif