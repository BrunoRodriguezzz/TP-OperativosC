#include "cache.h"

entrada_cache* cache = NULL;
int puntero_cache = 0;

// Inicializa la caché con la cantidad de entradas indicadas por la config
void inicializar_cache() {
    if (entradas_cache <= 0) {
        log_info(logger, "Cache deshabilitada (entradas = 0)");
        return;
    }

    cache = calloc(entradas_cache, sizeof(entrada_cache));
    pthread_mutex_init(&mutex_cache, NULL);
    log_info(logger, "Cache inicializada con %d entradas y reemplazo %s", entradas_cache, reemplazo_cache);
}

// Libera recursos de la caché al finalizar
void destruir_cache() {
    if (!cache) return;

    for (int i = 0; i < entradas_cache; i++) {
        if (cache[i].valido) {
            free(cache[i].contenido);
        }
    }

    free(cache);
    pthread_mutex_destroy(&mutex_cache);
}

// Busca una entrada válida en caché por PID y número de página
entrada_cache* buscar_en_cache(int pid, int pagina) {
    for (int i = 0; i < entradas_cache; i++) {
        if (cache[i].valido && cache[i].pid == pid && cache[i].pagina == pagina) {
            cache[i].uso = true;
            return &cache[i];
        }
    }
    return NULL;
}

// Lee una página desde la caché (si está habilitada)
char* leer_de_cache(int pid, int pagina) {
    pthread_mutex_lock(&mutex_cache);

    if (entradas_cache == 0) {
        pthread_mutex_unlock(&mutex_cache);
        return NULL; // Caché deshabilitada
    }

    entrada_cache* entrada = buscar_en_cache(pid, pagina);

    if (entrada != NULL) {
        log_info(logger, "CACHE HIT: PID %d - Página %d", pid, pagina);
        usleep(retardo_cache * 1000); // retardo simulado
        char* copia = strdup(entrada->contenido);  // devolver copia
        pthread_mutex_unlock(&mutex_cache);
        return copia;
    }

    log_info(logger, "CACHE MISS: PID %d - Página %d", pid, pagina);
    pthread_mutex_unlock(&mutex_cache);
    return NULL;
}

// Escribe una página en caché (si está habilitada)
void escribir_en_cache(int pid, int pagina, char* contenido) {
    pthread_mutex_lock(&mutex_cache);

    if (entradas_cache == 0) {
        pthread_mutex_unlock(&mutex_cache);
        return; // Caché deshabilitada
    }

    entrada_cache* entrada = buscar_en_cache(pid, pagina);

    if (entrada != NULL) {
        free(entrada->contenido);
        entrada->contenido = strdup(contenido);
        entrada->uso = true;
        entrada->modificada = true;
        usleep(retardo_cache * 1000);
        log_info(logger, "CACHE WRITE HIT: PID %d - Página %d", pid, pagina);
        pthread_mutex_unlock(&mutex_cache);
        return;
    }

    // Si no está en caché, cargarla y marcar como modificada
    cargar_en_cache(pid, pagina, contenido, true);
    pthread_mutex_unlock(&mutex_cache);
}

// Intenta cargar una página en caché. Si está llena, aplica reemplazo
void cargar_en_cache(int pid, int pagina, char* contenido, bool modificada) {
    for (int i = 0; i < entradas_cache; i++) {
        if (!cache[i].valido) {
            cache[i].pid = pid;
            cache[i].pagina = pagina;
            cache[i].contenido = strdup(contenido);
            cache[i].uso = true;
            cache[i].modificada = modificada;
            cache[i].valido = true;
            return;
        }
    }

    // Cache llena, aplicar algoritmo de reemplazo
    reemplazar_entrada_cache(pid, pagina, contenido, modificada);
}

// Reemplaza una entrada en caché (algoritmo CLOCK)
void reemplazar_entrada_cache(int pid, int pagina, char* contenido, bool modificada) {
    int reemplazada = -1;

    while (true) {
        entrada_cache* entrada = &cache[puntero_cache];

        if (!entrada->uso) {
            reemplazada = puntero_cache;
            break;
        }

        entrada->uso = false;
        puntero_cache = (puntero_cache + 1) % entradas_cache;
    }

    entrada_cache* victima = &cache[reemplazada];

    if (victima->modificada) {
        log_info(logger, "CACHE REEMPLAZO: Página modificada → escribir en memoria PID %d, Página %d", victima->pid, victima->pagina);
        int dir_fisica = traducir_pagina_a_fisica(victima->pid, victima->pagina);
        escribir_en_memoria(victima->pid, dir_fisica, victima->contenido, strlen(victima->contenido) + 1);
    }

    free(victima->contenido);
    victima->pid = pid;
    victima->pagina = pagina;
    victima->contenido = strdup(contenido);
    victima->uso = true;
    victima->modificada = modificada;
    victima->valido = true;

    puntero_cache = (puntero_cache + 1) % entradas_cache;
}

int traducir_pagina_a_fisica(int pid, int pagina) {
    int direccion_logica = pagina * tamanio_pagina();
    return traducir_a_fisica(direccion_logica);
}

// Al desalojar un proceso: vacía la caché y vuelca modificaciones a memoria
// void limpiar_cache_de_pid(int pid) {
//     pthread_mutex_lock(&mutex_cache);

//     for (int i = 0; i < entradas_cache; i++) {
//         if (cache[i].valido && cache[i].pid == pid) {
//             if (cache[i].modificada) {
//                 int dir_fisica = traducir_a_fisica(pid, cache[i].pagina * tamanio_pagina());
//                 escribir_en_memoria(pid, dir_fisica, cache[i].contenido, strlen(cache[i].contenido) + 1);
//             }
//             free(cache[i].contenido);
//             cache[i].valido = false;
//         }
//     }

//     pthread_mutex_unlock(&mutex_cache);
// }

// Devuelve un array de páginas modificadas para un PID, y las elimina de la cache
pagina_modificada* extraer_paginas_modificadas(int pid, int* cantidad) {
    pthread_mutex_lock(&mutex_cache);

    pagina_modificada* modificadas = malloc(sizeof(pagina_modificada) * entradas_cache);
    int total = 0;

    for (int i = 0; i < entradas_cache; i++) {
        if (cache[i].valido && cache[i].pid == pid) {
            if (cache[i].modificada) {
                modificadas[total].pagina = cache[i].pagina;
                modificadas[total].contenido = strdup(cache[i].contenido);
                total++;
            }

            free(cache[i].contenido);
            cache[i].valido = false;
        }
    }

    pthread_mutex_unlock(&mutex_cache);
    *cantidad = total;
    return modificadas;
}