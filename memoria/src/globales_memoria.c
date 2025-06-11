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

void iniciarMemoria() {
    // Semáforos
    pthread_mutex_init(&m_paginasDisponibles, NULL);
    pthread_mutex_init(&m_bit_map, NULL);
    pthread_mutex_init(&m_diccionario_de_procesos, NULL);
    pthread_mutex_init(&m_diccionario_de_metricas, NULL);
    pthread_mutex_init(&m_diccionario_de_paginas_por_proceso, NULL);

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
    log_debug(loggerMemoria, "Bit map inicializado con %d marcos", cantidad_marcos);
}