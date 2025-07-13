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
#include "swap.h"
#include "dump.h"

void iniciar_proceso(int socket_kernel); // Inicia el proceso creandolo dentro de memoria (incluye su tabla de página) y actualiza el tamaño disponible
t_proceso* crear_proceso(int pid, int tamanio, t_list* instrucciones);
//void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones);
char* crear_path_instrucciones(char* archivo_path);
//void crear_diccionario_tabla_de_paginas_porPID();
t_list* obtener_lista_instrucciones(int pid); // Crea la lista de instrucciones correspondientes al leer el archivo
void enviar_instruccion_a_cpu(int socket_cpu, pcb* PCB);
t_list* obtener_instrucciones(char* path);
void inicializar_metricas(t_metricas* metricas);
int realizar_swap(int pid);
int terminar_proceso(int pid);
void manejar_write_memoria(int socket_cliente);
void manejar_read_memoria(int socket_cliente);
int realizar_dump(int pid);
void enviarDatosCPU(int socket_cpu);
int procesarPedidoFrame(t_list* infoFrame); // Procesa el pedido de frame desde CPU
void enviarEntradasCPU(int socket_cpu);
void destruir_tabla_wrapper(void* tabla);
#endif