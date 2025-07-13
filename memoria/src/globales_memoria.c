#include "globales_memoria.h"

// loggerMemoria
t_log* loggerMemoria;

// CACA general
t_config_memoria* config_memoria;
t_list* bit_map; // Lista de booleanos que representa la disponibilidad de marcos en memoria
void* memoriaUsuario;

int paginasDisponibles; // Cantidad de páginas libres en memoria

// Diccionarios
t_dictionary* diccionario_de_procesos;
t_dictionary* diccionario_de_metricas;
t_dictionary* diccionario_de_paginas_por_proceso;
t_dictionary* diccionario_de_registro_de_swap;

// Semáforos
pthread_mutex_t m_paginasDisponibles;
pthread_mutex_t m_bit_map;
pthread_mutex_t m_diccionario_de_procesos;
pthread_mutex_t m_diccionario_de_metricas;
pthread_mutex_t m_diccionario_de_paginas_por_proceso;
pthread_mutex_t m_memoria_usuario;
pthread_mutex_t m_diccionario_de_registro_de_swap;

void iniciarMemoria() {
    // Semáforos
    pthread_mutex_init(&m_paginasDisponibles, NULL);
    pthread_mutex_init(&m_bit_map, NULL);
    pthread_mutex_init(&m_diccionario_de_procesos, NULL);
    pthread_mutex_init(&m_diccionario_de_metricas, NULL);
    pthread_mutex_init(&m_diccionario_de_paginas_por_proceso, NULL);
    pthread_mutex_init(&m_memoria_usuario, NULL);
    pthread_mutex_init(&m_diccionario_de_registro_de_swap, NULL);

    // Diccionario
    diccionario_de_metricas = dictionary_create();
    diccionario_de_procesos = dictionary_create();
    diccionario_de_paginas_por_proceso = dictionary_create();
    diccionario_de_registro_de_swap = dictionary_create();

    // Config
    inicializar_config("memoria.config");

    // loggerMemoria
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, log_level_from_string(config_memoria->log_level));

    // Inicializar bit_map
    inicializar_bit_map();

    // Inicializar memoria de usuario
    paginasDisponibles = config_memoria->tam_memoria / config_memoria->tam_pagina;
    memoriaUsuario = malloc(config_memoria->tam_memoria);
}

void inicializar_bit_map() {
    int cantidad_marcos = config_memoria->tam_memoria / config_memoria->tam_pagina;
    bit_map = list_create();
    for (int i = 0; i < cantidad_marcos; i++) {
        list_add(bit_map, (void*) false); // Inicializar todos los marcos como libres
    }
    log_debug(loggerMemoria, "Bitmap creado con: %d entradas.", list_size(bit_map));
}

void finalizar_proceso(t_proceso* proceso) {
    // Primero mostramos las métricas del proceso
    mostrar_metricas_proceso(proceso);
    char* pid_string = string_itoa(proceso->PID);

    // Liberamos las métricas del proceso
    pthread_mutex_lock(&m_diccionario_de_metricas);
    dictionary_remove_and_destroy(diccionario_de_metricas, pid_string, free);
    pthread_mutex_unlock(&m_diccionario_de_metricas);

    destruir_proceso(proceso); // Liberamos la memoria del proceso
    free(pid_string);
}

void mostrar_metricas_proceso(t_proceso* proceso) {
    int pid = proceso->PID;
    char* pid_string = string_itoa(pid);
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    free(pid_string);
    if (metricas != NULL) {
        log_info(loggerMemoria, "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
                 pid,  
                 metricas->accesos_a_tablas, 
                 metricas->instrucciones_solicitadas, 
                 metricas->bajadas_swap,
                 metricas->subidas_mem, 
                 metricas->lecturas_mem, 
                 metricas->escrituras_mem); // LOG OBLIGATORIO
    } else {
        log_error(loggerMemoria, "No se encontraron métricas para el proceso PID %d", pid);
    }
}

void destruir_proceso(t_proceso* proceso) {
    if (proceso == NULL) {
        return;
    }

    // Liberar las instrucciones del proceso
    if (proceso->instrucciones != NULL) {
        list_destroy_and_destroy_elements(proceso->instrucciones, free);
    }
    char* pid_string = string_itoa(proceso->PID);
    // Destruyo la tabla de páginas del proceso
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    t_tabla* tabla = dictionary_remove(diccionario_de_paginas_por_proceso, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);
    log_debug(loggerMemoria, "Destruyendo tabla de páginas del proceso PID: %d", proceso->PID);
    if(tabla != NULL) {
        destruir_tabla(tabla);
    }
    
    log_debug(loggerMemoria, "Destruyendo proceso PID: %d", proceso->PID);
    // Liberar el proceso
    pthread_mutex_lock(&m_diccionario_de_procesos);
    dictionary_remove_and_destroy(diccionario_de_procesos, pid_string, free);
    pthread_mutex_unlock(&m_diccionario_de_procesos);
    free(pid_string);
}

// void destruir_tabla(t_tabla* tabla) { 
//     if (!tabla || !tabla->entradas) return;
//     for (int i = 0; i < list_size(tabla->entradas); i++) {
//         t_entrada* ent = list_get(tabla->entradas, i);
//         if(ent != NULL) {
//             if (ent->tipo == ENTRADA_TABLA) {
//                 destruir_tabla(ent->ptr.tabla);
//             }
//             free(ent);
//         }
//     }
//     list_destroy(tabla->entradas);
//     free(tabla);
// }

void destruir_tabla(t_tabla* tabla) { 
    if (!tabla || !tabla->entradas) return;

    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada* ent = list_get(tabla->entradas, i);
        if (ent != NULL) {
            log_debug(loggerMemoria, "Liberando entrada %d de tipo %d", i, ent->tipo);

            if (ent->tipo == ENTRADA_TABLA && ent->ptr.tabla != NULL) {
                destruir_tabla(ent->ptr.tabla);
            }

            free(ent);
        }
    }

    list_destroy(tabla->entradas);
    free(tabla);
}

void cerrar_memoria() {
    log_destroy(loggerMemoria);
    free(memoriaUsuario);
    list_destroy_and_destroy_elements(bit_map, free);
    dictionary_destroy_and_destroy_elements(diccionario_de_procesos, free);
    dictionary_destroy_and_destroy_elements(diccionario_de_metricas, free);
    dictionary_destroy_and_destroy_elements(diccionario_de_paginas_por_proceso, free);
    dictionary_destroy_and_destroy_elements(diccionario_de_registro_de_swap, free);

    pthread_mutex_destroy(&m_paginasDisponibles);
    pthread_mutex_destroy(&m_bit_map);
    pthread_mutex_destroy(&m_diccionario_de_procesos);
    pthread_mutex_destroy(&m_diccionario_de_metricas);
    pthread_mutex_destroy(&m_diccionario_de_paginas_por_proceso);
    pthread_mutex_destroy(&m_memoria_usuario);
    pthread_mutex_destroy(&m_diccionario_de_registro_de_swap);
}