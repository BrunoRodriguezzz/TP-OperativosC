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

    // Inicializar swap file
    FILE* swapFile = fopen(config_memoria->path_swap, "w"); // lo abro al comienzo en escritura asi borra todo lo que tiene,
    fclose(swapFile); // y lo cierro inmediatamente

    // Inicializar memoria de usuario
    paginasDisponibles = config_memoria->tam_memoria / config_memoria->tam_pagina;
    memoriaUsuario = calloc(config_memoria->tam_memoria, 1); // inicializar memoria de usuario a 0
}

void inicializar_bit_map() {
    int cantidad_marcos = config_memoria->tam_memoria / config_memoria->tam_pagina;
    bit_map = list_create();
    for (int i = 0; i < cantidad_marcos; i++) {
        list_add(bit_map, (void*) false); // Inicializar todos los marcos como libres
    }
}


void destruir_proceso(t_proceso* proceso) {
    if (proceso == NULL) return;

    if (proceso->instrucciones != NULL) {
        list_destroy_and_destroy_elements(proceso->instrucciones, free);
    }

    free(proceso);
}

void destruir_tabla(t_tabla* tabla) { 
    if (!tabla || !tabla->entradas) return;

    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada* ent = list_get(tabla->entradas, i);
        if (ent != NULL) {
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