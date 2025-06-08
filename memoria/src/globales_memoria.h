#ifndef GLOBALES_MEMORIA_H_
#define GLOBALES_MEMORIA_H_


#include "config_memoria.h"
#include <commons/log.h>
#include <semaphore.h>
#include <pthread.h>
//#include "main.h"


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

// Globales 
extern t_config_memoria* config_memoria;
extern int memoriaUsuario;

// Semáforos
extern pthread_mutex_t m_memoriaUsuario;

// Diccionarios
extern t_dictionary* diccionario_de_procesos;
extern t_dictionary* diccionario_de_metricas;

// loggerMemoria
extern t_log* loggerMemoria;

// Funciones
void iniciarMemoria();

#endif