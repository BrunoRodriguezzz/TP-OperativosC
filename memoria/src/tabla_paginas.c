// Cada proceso tiene su tabla de páginas

#include "tabla_paginas.h"

void tabla_paginas_crear(t_proceso* proceso) {
    int paginas = calcular_numero_paginas(proceso->tamanio);
    // Creamos raíz multinivel
    t_tabla* raiz = crear_nivel(config_memoria->cant_niveles, paginas);
    // Guardar en el diccionario de páginas por proceso
    if (raiz == NULL) {
        log_error(loggerMemoria, "Error al crear la tabla de páginas para el PID: %d", proceso->PID);
        return; // Manejo de error
    }
    log_debug(loggerMemoria, "Tabla de páginas creada para el PID: %d con %d páginas", proceso->PID, paginas);
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    // Aseguramos que el diccionario esté bloqueado para evitar condiciones de carrera
    dictionary_put(diccionario_de_paginas_por_proceso, int_to_string(proceso->PID), raiz);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);
}


int calcular_numero_paginas(int tamanioProceso) {
    // Calculo el número de páginas que necesito
    int numeroPaginas = tamanioProceso / config_memoria->tam_pagina;
    if (tamanioProceso % config_memoria->tam_pagina != 0) {
        numeroPaginas++;
    }
    return numeroPaginas;
}

int int_pow(int base, int exp) {
    if (exp == 0) return 1;
    int result = base;
    while (--exp) result *= base;
    return result;
}

t_tabla* crear_nivel(int nivel_restantes, int paginas_por_cubrir) {
    if (paginas_por_cubrir <= 0) return NULL; // Caso borde
    
    t_tabla* tabla = malloc(sizeof(t_tabla));
    if (!tabla) return NULL;
    
    tabla->entradas = list_create();
    if (!tabla->entradas) {
        free(tabla);
        return NULL;
    }

    int maxEntradas = config_memoria->entradas_por_tabla;
    int cubierto_por_entrada = int_pow(maxEntradas, nivel_restantes-1);
    int grupos = (paginas_por_cubrir + cubierto_por_entrada - 1) / cubierto_por_entrada;

    for (int i = 0; i < grupos; i++) {
        t_entrada* ent = malloc(sizeof(t_entrada));
        if (!ent) goto error; // Liberar todo al fallar

        int restantes = paginas_por_cubrir - i * cubierto_por_entrada;
        int paginas_a_pasar = MIN(cubierto_por_entrada, restantes);

        if (nivel_restantes == 1) {
            ent->tipo = ENTRADA_MARCO;
            ent->ptr.marco = conseguir_marco_libre();
            if (ent->ptr.marco == -1) { // Asumiendo -1 = error
                free(ent);
                goto error;
            }
        } else {
            ent->tipo = ENTRADA_TABLA;
            ent->ptr.tabla = crear_nivel(nivel_restantes-1, paginas_a_pasar);
            if (!ent->ptr.tabla) {
                free(ent);
                goto error;
            }
        }
        list_add(tabla->entradas, ent);
    }
    return tabla;

error: // No entiendo como funciona el goto, pero es una forma de manejar errores
    // Liberar recursos creados hasta el error
    for (int j = 0; j < list_size(tabla->entradas); j++) {
        t_entrada* e = list_get(tabla->entradas, j);
        if (e->tipo == ENTRADA_TABLA) destruir_tabla(e->ptr.tabla);
        free(e);
    }
    list_destroy(tabla->entradas);
    free(tabla);
    return NULL;
}

void destruir_tabla(t_tabla* tabla) { // TODO: Remover del diccionario
    if (!tabla) return;
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada* ent = list_get(tabla->entradas, i);
        if (ent->tipo == ENTRADA_TABLA) {
            destruir_tabla(ent->ptr.tabla);
        }
        free(ent);
    }
    list_destroy(tabla->entradas);
    free(tabla);
}

int conseguir_marco_libre() {
    pthread_mutex_lock(&m_bit_map);
    for (int i = 0; i < (config_memoria->tam_memoria / config_memoria->tam_pagina); i++) {
        if (!list_get(bit_map, i)) { // Si el marco está libre
            list_replace(bit_map, i, (void*)true); // Marcar como ocupado
            pthread_mutex_unlock(&m_bit_map);
            return i; // Retornar el índice del marco libre
        }
    }
    pthread_mutex_unlock(&m_bit_map);
    return -1; // No hay marcos libres
}

char* int_to_string(int numero) {
    char* str = malloc(12); // Suficiente para un entero de 32 bits
    if (str == NULL) {
        perror("Error al asignar memoria");
        exit(EXIT_FAILURE);
    }
    snprintf(str, 12, "%d", numero); // Convierte el entero a string
    return str;
}

// Función auxiliar recursiva
void imprimir_tabla_rec(t_tabla* tabla, int nivel_actual, int entrada_padre) {
    if (!tabla) return;
    
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada* ent = list_get(tabla->entradas, i);
        
        // Sangría según nivel
        for (int j = 0; j < nivel_actual; j++) printf("│   ");
        
        if (ent->tipo == ENTRADA_TABLA) {
            printf("├── [Nivel %d] Entrada %d → Subtabla (hija)\n", 
                   nivel_actual, i);
            imprimir_tabla_rec(ent->ptr.tabla, nivel_actual + 1, i);
        } else {
            printf("├── [Nivel %d] Entrada %d → Marco Físico: %d\n", 
                   nivel_actual, i, ent->ptr.marco);
        }
    }
}

void tabla_paginas_imprimir(t_proceso* proceso) { // Es para debugging
    //Obtengo la tabla de páginas del proceso
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, int_to_string(proceso->PID));
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);
    if (tabla == NULL) {
        log_error(loggerMemoria, "No se encontró la tabla de páginas para el PID: %d", proceso->PID);
        return; // Manejo de error
    }

    // Imprimo la tabla de páginas
    printf("\nESTRUCTURA TABLA DE PÁGINAS - Proceso %d:\n", proceso->PID);
    printf("├── [Raíz] Nivel 0\n");
    imprimir_tabla_rec(tabla, 1, 0);
    printf("\n");
}