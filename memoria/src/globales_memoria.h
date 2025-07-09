#ifndef GLOBALES_MEMORIA_H_
#define GLOBALES_MEMORIA_H_

#include "config_memoria.h"
#include <commons/log.h>
#include <semaphore.h>
#include <pthread.h>
#include <commons/string.h>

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

// Tabla de páginas
typedef enum {
    ENTRADA_TABLA,    // Apunta a otro nivel
    ENTRADA_MARCO     // Apunta a un marco físico
} tipo_entrada_t;

typedef struct entrada {
    tipo_entrada_t tipo;
    union {
        struct t_tabla* tabla;  // si es ENTRADA_TABLA
        int marco;              // si es ENTRADA_MARCO
    } ptr;
} t_entrada;

typedef struct t_tabla {
    t_list* entradas;  // lista de t_entrada*
} t_tabla;

// Dump
typedef struct {
    t_proceso* proceso;
    int nro_instrucciones; // Número de instrucciones del proceso
    t_metricas* metricas;
    t_list* contenido_memoria; // Contenido de la memoria del proceso
} t_dump;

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
extern pthread_mutex_t m_memoria_usuario;
extern pthread_mutex_t m_diccionario_de_registro_de_swap;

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
void cerrar_memoria();
void destruir_tabla(t_tabla* tabla);
void finalizar_proceso(t_proceso* proceso);
void destruir_proceso(t_proceso* proceso);
void mostrar_metricas_proceso(t_proceso* proceso);

#endif