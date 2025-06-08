#include "globales_memoria.h"

// loggerMemoria
t_log* loggerMemoria;

// CACA general
t_config_memoria* config_memoria;

int memoriaUsuario;

// Diccionarios
t_dictionary* diccionario_de_procesos;
t_dictionary* diccionario_de_metricas;

// Semáforos
pthread_mutex_t m_memoriaUsuario;

void iniciarMemoria() {
    // Semáforos
    pthread_mutex_init(&m_memoriaUsuario, NULL);

    // Diccionario
    diccionario_de_metricas = dictionary_create();
    diccionario_de_procesos = dictionary_create();

    // Config
    inicializar_config("memoria.config");

    // loggerMemoria
    loggerMemoria = log_create("memoria.log", "MEMORIA", 1, log_level_from_string(config_memoria->log_level));
}
