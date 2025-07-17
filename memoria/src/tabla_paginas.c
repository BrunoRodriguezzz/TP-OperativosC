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
    char* pid_str = int_to_string(proceso->PID);
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    if(dictionary_has_key(diccionario_de_paginas_por_proceso, pid_str)) {
        log_error(loggerMemoria, "Ya hay una tabla de páginas para el PID: %d, se sobreescribe", proceso->PID);
    }
    dictionary_put(diccionario_de_paginas_por_proceso, pid_str, raiz);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);
}


int calcular_numero_paginas(int tamanioProceso) {
    // Calculo el número de páginas que necesito
    int numeroPaginas = tamanioProceso / config_memoria->tam_pagina;
    numeroPaginas = MAX(numeroPaginas, 1);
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
    t_list* marcosReservados = list_create(); // Lista para almacenar los marcos reservados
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
            ent->ptr.marco = conseguir_marco_libre(); // Me esta devolviendo -1
            if (ent->ptr.marco == -1) { // Asumiendo -1 = error
                log_error(loggerMemoria, "No estoy encontrando un marco en el bitmap.");
                free(ent);
                goto error;
            }
            list_add(marcosReservados, (void*)(intptr_t)ent->ptr.marco); // Reservar marco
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
    list_destroy(marcosReservados); // Liberar lista de marcos reservados
    return tabla;

error: 
    marcar_como_libre_bitmap(marcosReservados); // Liberar los marcos reservados
    list_destroy(marcosReservados); // Liberar la lista de marcos reservados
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

int conseguir_marco_libre() {
    pthread_mutex_lock(&m_bit_map);
    for (int i = 0; i < (config_memoria->tam_memoria / config_memoria->tam_pagina); i++) {
        if (!(bool)(intptr_t)list_get(bit_map, i)) { // Si el marco está libre. Convierto el puntero a entero y luego a booleano
            list_replace(bit_map, i, (void*)(intptr_t)true); // Marcar como ocupado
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

t_list* obtenerPaginasProceso(t_proceso* proceso) { // Ante un error devuelve NULL
    char* pid_string = int_to_string(proceso->PID);
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);
    
    if (tabla == NULL) {
        log_error(loggerMemoria, "No se encontró la tabla de páginas para el PID: %d", proceso->PID);
        free(pid_string); // Liberar la cadena de PID
        return NULL; // Manejo de error
    }

    t_list* paginas = list_create(); // Crear lista para almacenar los marcos físicos

    obtenerPaginas(paginas, tabla, pid_string); // La función recursiva llena la lista con los marcos físicos

    if (list_is_empty(paginas)) { // Si no se obtuvieron páginas
        log_error(loggerMemoria, "Error al obtener las páginas del proceso %d", proceso->PID);
        free(pid_string); // Liberar la cadena de PID
        list_destroy(paginas); // Liberar la lista vacía
        return NULL; // Manejo de error
    }

    // Hubo un acceso a la tabla de páginas --> hay que actualizar las métricas
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    
    if (metricas != NULL){
        metricas->accesos_a_tablas++;
    }
    
    free(pid_string); // Liberar la cadena de PID
    return paginas;
}

void obtenerPaginas(t_list* paginas, t_tabla* tabla, char* pid_string) {
    if (tabla == NULL) return; // Caso base

    pthread_mutex_lock(&m_diccionario_de_metricas); // Mutex para evitar concurrencia
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    metricas->accesos_a_tablas++;
    pthread_mutex_unlock(&m_diccionario_de_metricas); // Cierro el mutex

    for (int i = 0; i < list_size(tabla->entradas); i++) { // Itero según las entradas que haya.
        t_entrada* ent = list_get(tabla->entradas, i); // Obtengo la entrada actual
        if (ent->tipo == ENTRADA_MARCO) { // Es un marco físico
            list_add(paginas, (void*)(intptr_t)ent->ptr.marco); // Agregar marco físico
        } else if (ent->tipo == ENTRADA_TABLA) { // Es una subtabla
            obtenerPaginas(paginas, ent->ptr.tabla, pid_string); // Llamada recursiva para subtabla
        }
    }
}

t_list* obtenerContenido(t_list* paginas) {
    t_list* listaContenido = list_create(); // TODO: hay que liberarlo con list_destroy_and_destroy_elements(listaContenido, free);
    for (int i = 0; i < list_size(paginas); i++) { // Itero según las páginas que haya.
        int marco = (int)(intptr_t)list_get(paginas, i); // Obtengo el marco físico
        void* contenido = calloc(1, config_memoria->tam_pagina); // Reservo memoria para la página y la inicializo a cero (lo hago porq valgrind me dice que puedo estar guardando basura en el memcpy)
        //void* contenido = malloc(config_memoria->tam_pagina); // Reservo memoria para la página
        if (contenido == NULL) {
            perror("Error al asignar memoria para la página");
            exit(EXIT_FAILURE);
        }
        // Copio el contenido de la memoria de usuario al espacio reservado
        pthread_mutex_lock(&m_memoria_usuario); // Sección crítica para evitar concurrencia
        memcpy(contenido, memoriaUsuario + (marco * config_memoria->tam_pagina), config_memoria->tam_pagina);
        pthread_mutex_unlock(&m_memoria_usuario); // Cerramos el mutex
        // Agrego a la lista el contenido que lei.
        list_add(listaContenido, contenido);
    }
    return listaContenido;
}

void marcar_como_libre_bitmap(t_list* paginas) {
    pthread_mutex_lock(&m_bit_map);
    for (int i = 0; i < list_size(paginas); i++) { // Itero según las páginas que haya.
        int marco = (int)(intptr_t)list_get(paginas, i); // Obtengo el marco físicoS
        list_replace(bit_map, marco, (void*)(intptr_t)false); // Marcar como libre
    }
    pthread_mutex_unlock(&m_bit_map);
}

void cargar_pagina_en_memoria(void* pagina, int marco, int PID) {
    if (pagina == NULL || marco < 0 || marco >= list_size(bit_map)) {
        log_error(loggerMemoria, "Error al cargar la página en memoria: Parámetros inválidos");
        return; // Manejo de error
    }
    int direccion_fisica = marco * config_memoria->tam_pagina; // Calcular dirección física
    // Copiar el contenido de la página a la memoria de usuario
    pthread_mutex_lock(&m_memoria_usuario); // Sección crítica para evitar concurrencia
    memcpy(memoriaUsuario + direccion_fisica, pagina, config_memoria->tam_pagina);
    pthread_mutex_unlock(&m_memoria_usuario); // Cerramos el mutex
    log_info(loggerMemoria, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", PID, direccion_fisica, config_memoria->tam_pagina);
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
    char* pid_string = int_to_string(proceso->PID);
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, pid_string);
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
    free(pid_string); // Liberar la cadena de PID
}

// ---

int obtener_marco(t_tabla* tabla, int direccion_logica, int pid) {
    int nivel_actual = 0;
    int entradas_por_tabla = config_memoria->entradas_por_tabla;
    int desplazamiento = direccion_logica;
    int niveles = config_memoria->cant_niveles;

    char* pid_string = int_to_string(pid);

    while (tabla != NULL) { // --> Iterando sobre la tabla. Si tabla != Null --> Hay entradas --> Hay que buscar marcos.
        // Actualizar métricas
        pthread_mutex_lock(&m_diccionario_de_metricas); // --> Mutex zona crítica
        t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string); // --> Obtengo las métricas del proceso
        if (metricas) {
            metricas->accesos_a_tablas++; // --> Actualizo el valor
        }
        pthread_mutex_unlock(&m_diccionario_de_metricas); // --> Cierro el mutex.

        // retardo de acceso
        if (config_memoria->retardo_memoria > 0) {
            usleep(config_memoria->retardo_memoria * 1000); // --> Retardo por acceso a memoria --> "Duerme" el sistema durante X tiempo.
        }
        
        // Calcular índice en la tabla actual
        int pot = int_pow(entradas_por_tabla, niveles - nivel_actual - 1); 
        int indice = desplazamiento / pot; // --> Nos devuelve el indice de la tabla al cual tenemos que acceder
        desplazamiento %= pot; // --> Actualiza el desplazamiento.

        t_entrada* entrada = list_get(tabla->entradas, indice); // --> Obtengo la entrada usando el índice
        if (entrada->tipo == ENTRADA_MARCO) { // --> Es lo que busco --> Lo retorno
            return entrada->ptr.marco; // Retorna el marco físico
        } else if (entrada->tipo == ENTRADA_TABLA) { // --> Estoy en otra tabla --> Volver hacer el mismo procedimiento.
            tabla = entrada->ptr.tabla; // Baja al siguiente nivel
        } else {
            log_error(loggerMemoria, "Entrada inválida en la tabla de páginas");
            return -1; // Error
        }

        nivel_actual++; // --> Incremento nivel para cuentas.
    }

    free(pid_string);
    log_error(loggerMemoria, "No se encontró el marco para la dirección lógica %d", direccion_logica);
    return -1; // Error
}

void* leer_pagina_completa(int direccion_fisica) { // leemos la pagina creada
    // valida que la direccion fisica este dentro del rango de la memoria
    if (direccion_fisica < 0 || direccion_fisica >= config_memoria->tam_memoria) { // analiza que la direccion fisica este en el rango del tamaño de la memoria
        log_error(loggerMemoria, "Dirección física inválida: fuera de rango (%d)", direccion_fisica); // indica que esta fuera de dicho rango
        return NULL;
    }

    // valida que la direccion fisica este alineada al inicio de una página
    if (direccion_fisica % config_memoria->tam_pagina != 0) { // --> Verifica que la dirrección física sea un múltiplo del tamaño de la página (si no es un múltiplo, no estaría apuntando al inicio de una página y por ende no estaría leyendo la página completa)
        log_error(loggerMemoria, "Dirección física inválida: no está alineada al inicio de una página (%d)", direccion_fisica); // no esta dentro del rango del tam de pagina
        return NULL;
    }

    // Reservar memoria para el contenido de la pagina
    void* buffer = malloc(config_memoria->tam_pagina); 
    if (!buffer) { // si es distinto al valor que se reserva, no se le puede asignar (tambien podemos plantear buffer == NULL)
        log_error(loggerMemoria, "Error al asignar memoria para leer la página completa");
        return NULL; // este return indica que hubo un error al reservar memoria y también hago un return para que no se siga ejecutando el resto de la función
    }

    // Sincronización para acceso a memoriaUsuario
    pthread_mutex_lock(&m_memoria_usuario); // seccion critica, metemos un mutex para q no haya concurrencia
    memcpy(buffer, memoriaUsuario + direccion_fisica, config_memoria->tam_pagina); // toda la memoria que tenemos en usuario la pasamos al buffer (leemos una página únicamente)
    pthread_mutex_unlock(&m_memoria_usuario); // cerramos el mutex

    log_info(loggerMemoria, "Página leída correctamente desde la dirección física: %d", direccion_fisica); // se leyo la pagina de 10!
    return buffer; // retorna un valor -- es el buffer con el contenido de la pagina leida (más específicamente, un puntero al contenido de la página leída)
}

void actualizar_pagina_completa(int direccion_fisica, void* contenido, int pid) { // actualizamos la pagina en su totalidad
    if (direccion_fisica < 0 || direccion_fisica >= config_memoria->tam_memoria) { // chequeamos que la dir fisica este en el rango de la memoria
        log_error(loggerMemoria, "Dirección física inválida: fuera de rango (%d)", direccion_fisica); //indica que esta fuera del rango
        return; 
    }

    if (direccion_fisica % config_memoria->tam_pagina != 0) { // chequeamos que la dir fisica este alineada a una pagina
        log_error(loggerMemoria, "Dirección física inválida: no está alineada al inicio de una página (%d)", direccion_fisica); //no esta alineada
        return;
    }

    if (contenido == NULL) { // aca vemos si el contenido es nulo
        log_error(loggerMemoria, "El Contenido es nulo, no se puede actualizar la página"); // indica que el contenido es nulo, entonces no se puede actualizar
        return;
    }

    pthread_mutex_lock(&m_memoria_usuario); // seccion critica, metemos un mutex para q no haya concurrencia
    memcpy(memoriaUsuario + direccion_fisica, contenido, config_memoria->tam_pagina); // metemos el contenido a la memoria de usuario en la direccion fisica
    pthread_mutex_unlock(&m_memoria_usuario); // cerramos el mutex

    // FALTA: Actualizar métricas de escritura

    log_info(loggerMemoria, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Tamaño: %d", pid, direccion_fisica, config_memoria->tam_pagina); // indica que se escribio correctamente en la pagina
}

// int conseguirFrame(t_tabla* tabla, t_list* infoFrame) {
//     t_list* entradasNiv; 
//     for(int nivel = 1; nivel < config_memoria->cant_niveles; nivel++){
//         entradasNiv = tabla->entradas;
//         tabla = list_get(entradasNiv, *(int*)list_get(infoFrame, nivel));
//     }
//     entradasNiv = tabla->entradas; // Entradas de nivel final
//     int ultima_entrada = *(int*) list_get(infoFrame, (config_memoria->cant_niveles)-1);

//     return ultima_entrada;
// }

int conseguirFrame(t_tabla* tabla, t_list* infoFrame) {
    for (int nivel = 0; nivel < config_memoria->cant_niveles - 1; nivel++) {
        int entrada_indice = *(int*)list_get(infoFrame, nivel);
        t_entrada* entrada = list_get(tabla->entradas, entrada_indice);
        if (entrada->tipo != ENTRADA_TABLA) {
            log_error(loggerMemoria, "Entrada no es una tabla en el nivel %d", nivel);
            return -1;
        }
        tabla = entrada->ptr.tabla;
    }

    int ultima_entrada = *(int*)list_get(infoFrame, config_memoria->cant_niveles - 1);
    t_entrada* entrada_final = list_get(tabla->entradas, ultima_entrada);

    if (entrada_final->tipo != ENTRADA_MARCO) {
        log_error(loggerMemoria, "Entrada final no es un marco físico");
        return -1;
    }
    if (entrada_final->tipo == ENTRADA_TABLA) {
        log_error(loggerMemoria, "Entrada final es una tabla, no se puede obtener marco físico");
        return -1;
    }

    return entrada_final->ptr.marco;
}