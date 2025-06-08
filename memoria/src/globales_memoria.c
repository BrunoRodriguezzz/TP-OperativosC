#include "globales_memoria.h"

// CACA general
t_config_memoria* config_memoria;

int memoriaUsuario;

// Diccionarios
t_dictionary* diccionario_de_procesos;
t_dictionary* diccionario_de_metricas;

// Semáforos

pthread_mutex_t m_memoriaUsuario;
