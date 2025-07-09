#ifndef MMU_CPU_H_
#define MMU_CPU_H_

#include <math.h>
#include <stdint.h>
#include <main.h>

extern int cant_entradas_tabla;
//extern int tamanio_pagina;
//extern int conexion_memoria;
int tamanio_pagina(void);
int obtener_cantidad_entradas_tabla();
int obtener_direccion_fisica(int tabla_final, int entrada, int socconexion_memoriaet_memoria);
int obtener_tabla_nivel_1(int pid);
int obtener_tabla_siguiente(int tabla_actual, int entrada);
int traducir_a_fisica(int direccion_logica);
int pedir_frame_a_memoria(int pid, int* entradas);

#endif