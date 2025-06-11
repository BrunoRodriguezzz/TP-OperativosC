#include "globales_memoria.h"

// loggerMemoria
t_log* loggerMemoria;

// CACA general
t_config_memoria* config_memoria;
t_list* bit_map; // Lista de booleanos que representa la disponibilidad de marcos en memoria

int memoriaUsuario;

// Diccionarios
t_dictionary* diccionario_de_procesos;
t_dictionary* diccionario_de_metricas;
t_dictionary* diccionario_de_paginas_por_proceso;

// Semáforos
pthread_mutex_t m_memoriaUsuario;
pthread_mutex_t m_bit_map;

void iniciarMemoria() {
    // Semáforos
    pthread_mutex_init(&m_memoriaUsuario, NULL);
    pthread_mutex_init(&m_bit_map, NULL);

    // Diccionario
    diccionario_de_metricas = dictionary_create();
    diccionario_de_procesos = dictionary_create();
    diccionario_de_paginas_por_proceso = dictionary_create();

    // Config
    inicializar_config("memoria.config");

    // loggerMemoria
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, log_level_from_string(config_memoria->log_level));

    // Inicializar bit_map
    inicializar_bit_map();
}

void inicializar_bit_map() {
    int cantidad_marcos = config_memoria->tam_memoria / config_memoria->tam_pagina;
    bit_map = list_create();
    for (int i = 0; i < cantidad_marcos; i++) {
        bool* marco_libre = malloc(sizeof(bool));
        *marco_libre = false;
        list_add(bit_map, marco_libre); // Inicializar todos los marcos como libres
    }
    log_debug(loggerMemoria, "Bit map inicializado con %d marcos", cantidad_marcos);
}