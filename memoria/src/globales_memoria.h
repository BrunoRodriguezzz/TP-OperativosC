#ifndef GLOBALES_MEMORIA_H_
#define GLOBALES_MEMORIA_H_

#include "config_memoria.h"
#include <commons/log.h>
#include <semaphore.h>
#include <pthread.h>

// Métricas
typedef struct { //cantidad
    int accesos_a_tablas;
    int instrucciones_solicitadas;
    int bajadas_swap;
    int subidas_mem;
    int lecturas_mem;
    int escrituras_mem;
} t_metricas;

// Proceso
typedef struct {
    int tamanio;
    int PID;
    t_list* instrucciones;
} t_proceso;

// Registro de swap
typedef struct {
    int PID;
    int numero_paginas; // --> número de páginas guardado
    long offset;           // --> A partir de donde tengo que leer en el archivo
} t_registro_swap;

// Globales 
extern t_config_memoria* config_memoria;
extern int paginasDisponibles;
extern t_list* bit_map; // Bitmap TRUE -> Ocupado, FALSE -> Libre
extern void* memoriaUsuario;

// Semáforos
extern pthread_mutex_t m_paginasDisponibles;
extern pthread_mutex_t m_bit_map;
extern pthread_mutex_t m_diccionario_de_procesos;
extern pthread_mutex_t m_diccionario_de_metricas;
extern pthread_mutex_t m_diccionario_de_paginas_por_proceso;

// Diccionarios
extern t_dictionary* diccionario_de_procesos;
extern t_dictionary* diccionario_de_metricas;
extern t_dictionary* diccionario_de_paginas_por_proceso;
extern t_dictionary* diccionario_de_registro_de_swap;

// loggerMemoria
extern t_log* loggerMemoria;

// Funciones
void iniciarMemoria();
void inicializar_bit_map();

#endif