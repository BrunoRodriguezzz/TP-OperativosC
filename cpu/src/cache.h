#ifndef CACHE_H
#define CACHE_H

#include "main.h"

typedef struct {
    int pid;
    int pagina;
    char* contenido;
    bool modificada;
    bool uso;
    bool valido;
} entrada_cache;

typedef struct {
    int pagina;
    char* contenido;
} pagina_modificada;

extern entrada_cache* cache;
extern pthread_mutex_t mutex_cache;

// Variables globales definidas en otro lugar
extern t_log* logger;
extern int entradas_cache;
extern char* reemplazo_cache;
extern int retardo_cache;
extern int conexion_memoria;
extern int TAM_PAGINA;

// Funciones auxiliares externas
extern int tamanio_pagina();
extern int traducir_a_fisica(int dir_logica);
extern void escribir_en_memoria(int pid, int dir_fisica, char* contenido, int tam);

void inicializar_cache();
void destruir_cache();

char* leer_de_cache(int pid, int pagina);
void escribir_en_cache(int pid, int pagina, char* contenido);
void cargar_en_cache(int pid, int pagina, char* contenido, bool modificada);
void reemplazar_entrada_cache(int pid, int pagina, char* contenido, bool modificada);
//void limpiar_cache_de_pid(int pid);
pagina_modificada* extraer_paginas_modificadas(int pid, int* cantidad);
int traducir_pagina_a_fisica(int pid, int pagina);

#endif