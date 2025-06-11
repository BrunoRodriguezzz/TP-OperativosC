#ifndef MEMINST_H_
#define MEMINST_H_

#include "globales_memoria.h"
#include "string.h"
#include <utils/paquetes.h>
#include <utils/conexiones.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/string.h>
#include "tabla_paginas.h"

void leer_archivo(int socket_kernel);
t_proceso* crear_proceso(int pid, int tamanio, t_list* instrucciones);
//void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones);
char* crear_path_instrucciones(char* archivo_path);
//void crear_diccionario_tabla_de_paginas_porPID();
t_list* obtener_lista_instrucciones(int pid);
void enviar_instruccion_a_cpu(int socket_cpu, pcb* PCB);
t_list* obtener_instrucciones(char* path);
void inicializar_metricas(t_metricas* metricas);

#endif