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

// Busca si una página de un proceso ya está en la caché.
entrada_cache* buscar_en_cache(int pid, int pagina) {
    for (int i = 0; i < entradas_cache; i++) {
        if (cache[i].valido && cache[i].pid == pid && cache[i].pagina == pagina) {
            cache[i].uso = true; // Marca el bit de uso en true (para algoritmo CLOCK)
            return &cache[i]; // Devuelve un puntero a la entrada encontrada
        }
    }
    return NULL; // entrada no encontrada
}

// Se llama cuando la CPU hace un READ.
char* leer_de_cache(int pid, int pagina) {
    pthread_mutex_lock(&mutex_cache);

    if (entradas_cache == 0 || cache == NULL) {
        pthread_mutex_unlock(&mutex_cache);
        return NULL; // Caché deshabilitada
    }

    entrada_cache* entrada = buscar_en_cache(pid, pagina);

    if (entrada != NULL) { // cache hit
        log_info(logger, "PID: %d - CACHE HIT - Página: %d", pid, pagina);
        entrada->uso = true;
        usleep(retardo_cache * 1000); // retardo simulado
        char* copia = strdup(entrada->contenido);  // devolver copia
        pthread_mutex_unlock(&mutex_cache);
        return copia;
    }

    // else -> cache miss
    log_info(logger, "CACHE MISS: PID %d - Página %d", pid, pagina);
    pthread_mutex_unlock(&mutex_cache);
    return NULL;
}

// Se llama cuando la CPU hace un WRITE
void escribir_en_cache(int pid, int pagina, char* contenido, int instruccion) { // 0: read  1: write 

    pthread_mutex_lock(&mutex_cache);

    if (entradas_cache == 0 || cache == NULL) {
        pthread_mutex_unlock(&mutex_cache);
        return; // Caché deshabilitada
    }

    entrada_cache* entrada = buscar_en_cache(pid, pagina);

    if (entrada != NULL) { // se reemplaza el contenido y se marca la página como modificada
        free(entrada->contenido);
        entrada->contenido = strdup(contenido);
        entrada->uso = true;
        if(instruccion == 1){
            entrada->modificada = true;
        }
        usleep(retardo_cache * 1000);
        log_info(logger, "CACHE WRITE HIT: PID %d - Página %d", pid, pagina);
        log_debug(logger, "En escribir -> bit uso=%d, modificado=%d", entrada->uso, entrada->modificada);
        pthread_mutex_unlock(&mutex_cache);
        return;
    }

    // Si no está en caché, se carga como nueva entrada
    if(instruccion == 0) {
        cargar_en_cache(pid, pagina, contenido, false); // no se modifica
    }
    else if(instruccion == 1) {
        cargar_en_cache(pid, pagina, contenido, true);
    }
    pthread_mutex_unlock(&mutex_cache);
}

// Intenta encontrar un slot libre en la caché
void cargar_en_cache(int pid, int pagina, char* contenido, bool modificada) {
    // si lo encuentra, carga ahí la entrada con su contenido
    for (int i = 0; i < entradas_cache; i++) {
        if (!cache[i].valido) {
            cache[i].pid = pid;
            cache[i].pagina = pagina;
            cache[i].contenido = strdup(contenido);
            cache[i].uso = true;
            cache[i].modificada = modificada;
            cache[i].valido = true;
            log_info(logger, "PID: %d - Cache Add - Pagina: %d", pid, pagina);
            return;
        }
    }

    // Cache llena, entonces hay que aplicar un algoritmo de reemplazo para para reemplazar alguna
    reemplazar_entrada_cache(pid, pagina, contenido, modificada);
}

// Aplica algoritmo CLOCK para encontrar una víctima
void reemplazar_entrada_cache(int pid, int pagina, char* contenido, bool esModificada) {
    int reemplazada = -1;

    if (strcmp(reemplazo_cache, "CLOCK") == 0) {
        // CLOCK simple
        while (true) { // Busca la primera entrada con uso == false
            entrada_cache* entrada = &cache[puntero_cache];

            if (!entrada->uso) { // Si uso == true, lo pone en false y avanza el puntero
                reemplazada = puntero_cache;
                break;
            }

            entrada->uso = false;
            puntero_cache = (puntero_cache + 1) % entradas_cache;
        }

    } else if (strcmp(reemplazo_cache, "CLOCK-M") == 0) {
        // CLOCK-M: buscar clase 0 (uso = 0, modificada = 0)
        for (int intento = 0; /*intento < 2 &&*/ reemplazada == -1; intento++) {
            for (int i = 0; i < entradas_cache; i++) {
                entrada_cache* entrada = &cache[puntero_cache];

                if (!entrada->uso && !entrada->modificada) {
                    reemplazada = puntero_cache;
                    break;
                }

                puntero_cache = (puntero_cache + 1) % entradas_cache;
            }

            if (reemplazada != -1) break;

            // buscar clase 1 (uso = 0, modificada = 1)
            for (int i = 0; i < entradas_cache; i++) {
                entrada_cache* entrada = &cache[puntero_cache];

                if (!entrada->uso && entrada->modificada) {
                    reemplazada = puntero_cache;
                    break;
                }

                cache[puntero_cache].uso = false;
                puntero_cache = (puntero_cache + 1) % entradas_cache;
            }

            if (reemplazada != -1) break;

            // Si no encontró, pone uso = 0 a todas las entradas y vuelve a intentar
            // for (int i = 0; i < entradas_cache; i++) {
            //     cache[i].uso = false;
            // }
        }
    }

    // Si aún no encontró por seguridad reemplazamos la entrada actual
    // if (reemplazada == -1) {
    //     reemplazada = puntero_cache;
    // }

    entrada_cache* victima = &cache[reemplazada];

    if (victima->modificada) { // Si la página estaba modificada, hay que escribirla en memoria 
        log_info(logger, "CACHE REEMPLAZO: Página modificada → escribir en memoria PID %d, Página %d", victima->pid, victima->pagina);
        log_debug(logger, "En reemplazo al final -> bit uso=%d, modificado=%d", victima->uso, victima->modificada);
        int dir_fisica = traducir_pagina_a_fisica(victima->pid, victima->pagina);
        escribir_en_memoria(victima->pid, dir_fisica, victima->contenido, strlen(victima->contenido) + 1); // sobrescribe esa entrada con la nueva página y datos
        int frame = dir_fisica / TAM_PAGINA;
        log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", victima->pid, victima->pagina, frame);
    }
    else {
        log_info(logger, "CACHE REEMPLAZO: Página no modificada → no escribir en memoria PID %d, Página %d", victima->pid, victima->pagina);
    }

    free(victima->contenido);
    victima->pid = pid;
    victima->pagina = pagina;
    victima->contenido = strdup(contenido);
    victima->uso = true;
    victima->modificada = esModificada;
    victima->valido = true;

    puntero_cache = (puntero_cache + 1) % entradas_cache;
}

int traducir_pagina_a_fisica(int pid, int pagina) {
    int direccion_logica = pagina * TAM_PAGINA;
    return traducir_a_fisica(direccion_logica);
}

// Devuelve un array de páginas modificadas para un PID, y las elimina de la cache
// Se usa cuando el proceso es desalojado o finalizado
pagina_modificada* extraer_paginas_modificadas(int pid, int* cantidad) {
    pthread_mutex_lock(&mutex_cache);

    pagina_modificada* modificadas = malloc(sizeof(pagina_modificada) * entradas_cache);
    int total = 0;

    for (int i = 0; i < entradas_cache; i++) { // Recorre la caché y busca entradas del pid actual
        if (cache[i].valido && cache[i].pid == pid) {
            if (cache[i].modificada) { // Si están modificadas, guarda su número de página y una copia de su contenido
                modificadas[total].pagina = cache[i].pagina;
                modificadas[total].contenido = strdup(cache[i].contenido);
                total++;
            }

            free(cache[i].contenido); // Libera su contenido y marca la entrada como inválida
            cache[i].valido = false;
        }
    }

    pthread_mutex_unlock(&mutex_cache);
    *cantidad = total; // cantidad de páginas modificadas que se encontraron
    return modificadas; // Devuelve un array de estructuras pagina_modificada con la info de cada una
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