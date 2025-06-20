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

t_list* obtenerPaginasProceso(t_proceso* proceso) {
    char* pid_string = int_to_string(proceso->PID);
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);
    
    if (tabla == NULL) {
        log_error(loggerMemoria, "No se encontró la tabla de páginas para el PID: %d", proceso->PID);
        return NULL; // Manejo de error
    }

    t_list* paginas = list_create(); // Crear lista para almacenar los marcos físicos

    obtenerPaginas(paginas, tabla); // La función recursiva llena la lista con los marcos físicos

    if (paginas == NULL) { // Si no se obtuvieron páginas
        log_error(loggerMemoria, "Error al obtener las páginas del proceso %d", proceso->PID);
        list_destroy(paginas); // Liberar la lista vacía
        return NULL; // Manejo de error
    }

    // Hubo un acceso a la tabla de páginas --> hay que actualizar las métricas
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_metricas);

    metricas->accesos_a_tablas++;
    free(pid_string); // Liberar la cadena de PID
    return paginas;
}

void obtenerPaginas(t_list* paginas, t_tabla* tabla) {
    if (tabla == NULL) return; // Caso base

    for (int i = 0; i < list_size(tabla->entradas); i++) { // Itero según las entradas que haya.
        t_entrada* ent = list_get(tabla->entradas, i); // Obtengo la entrada actual
        if (ent->tipo == ENTRADA_MARCO) { // Es un marco físico
            list_add(paginas, (void*)(intptr_t)ent->ptr.marco); // Agregar marco físico
        } else if (ent->tipo == ENTRADA_TABLA) { // Es una subtabla
            obtenerPaginas(paginas, ent->ptr.tabla); // Llamada recursiva para subtabla
        }
    }
}

t_list* obtenerContenido(t_list* paginas) {
    t_list* listaContenido = list_create();
    for (int i = 0; i < list_size(paginas); i++) { // Itero según las páginas que haya.
        int marco = (int)(intptr_t)list_get(paginas, i); // Obtengo el marco físico
        void* contenido = malloc(config_memoria->tam_pagina); // Reservo memoria para la página
        if (contenido == NULL) {
            perror("Error al asignar memoria para la página");
            exit(EXIT_FAILURE);
        }
        // Copio el contenido de la memoria de usuario al espacio reservado
        memcpy(contenido, memoriaUsuario + (marco * config_memoria->tam_pagina), config_memoria->tam_pagina);
        // Agrego a la lista el contenido que lei.
        list_add(listaContenido, contenido);
    }
    return listaContenido;
}

void marcar_como_libre_bitmap(t_list* paginas) {
    pthread_mutex_lock(&m_bit_map);
    for (int i = 0; i < list_size(paginas); i++) { // Itero según las páginas que haya.
        int marco = (int)(intptr_t)list_get(paginas, i); // Obtengo el marco físico
        list_replace(bit_map, marco, (void*)false); // Marcar como libre
    }
    pthread_mutex_unlock(&m_bit_map);
}

void marcar_paginas_ocupadas(t_tabla* tabla) { // Marco las páginas ocupadas en el bitmap
    if (tabla == NULL) return; // Caso base

    t_list* paginas = list_create(); // Lista para almacenar los marcos ocupados
    obtenerPaginas(paginas, tabla); // Llenar la lista con los marcos físicos
    if (paginas == NULL) {
        log_error(loggerMemoria, "Error al obtener las páginas del proceso");
        return; // Manejo de error
    }
    pthread_mutex_lock(&m_bit_map);
    for (int i = 0; i < list_size(paginas); i++) { // Itero según las páginas que haya.
        int marco = (int)(intptr_t)list_get(paginas, i); // Obtengo el marco físico
        if (marco >= 0 && marco < list_size(bit_map)) { // Verifico que el marco esté dentro del rango
            list_replace(bit_map, marco, (void*)true); // Marcar como ocupado
        } else {
            log_error(loggerMemoria, "Marco %d fuera de rango en el bitmap", marco);
        }
    }
    pthread_mutex_unlock(&m_bit_map);
    list_destroy(paginas); // Liberar la lista de marcos ocupados
}

void cargar_pagina_en_memoria(void* pagina, int marco, int PID) {
    if (pagina == NULL || marco < 0 || marco >= list_size(bit_map)) {
        log_error(loggerMemoria, "Error al cargar la página en memoria: Parámetros inválidos");
        return; // Manejo de error
    }
    int direccion_fisica = marco * config_memoria->tam_pagina; // Calcular dirección física
    // Copiar el contenido de la página a la memoria de usuario
    memcpy(memoriaUsuario + direccion_fisica, pagina, config_memoria->tam_pagina);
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

// int obtener_marco(t_tabla* tabla, int direccion_logica, int pid) {
//     int nivel_actual = 0;
//     int entradas_por_tabla = config_memoria->entradas_por_tabla;
//     int desplazamiento = direccion_logica;
//     int niveles = config_memoria->cant_niveles;

//     char* pid_str = int_to_string(pid);

//     while (tabla != NULL) {
//         // Aplicar retardo
//         usleep(config_memoria->retardo_memoria * 1000);

//         // Métricas
//         pthread_mutex_lock(&m_diccionario_de_metricas);
//         t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_str);
//         if (metricas) metricas->accesos_a_tablas++;
//         pthread_mutex_unlock(&m_diccionario_de_metricas);

//         // Cálculo de índice
//         int pot = int_pow(entradas_por_tabla, niveles - nivel_actual - 1);
//         int indice = desplazamiento / pot;
//         desplazamiento %= pot;

//         if (indice < 0 || indice >= list_size(tabla->entradas)) {
//             log_error(loggerMemoria, "Índice fuera de rango: %d en nivel %d", indice, nivel_actual);
//             free(pid_str);
//             return -1;
//         }

//         t_entrada* entrada = list_get(tabla->entradas, indice);
//         if (entrada->tipo == ENTRADA_MARCO) {
//             log_info(loggerMemoria, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", pid, direccion_logica, entrada->ptr.marco);
//             free(pid_str);
//             return entrada->ptr.marco;
//         } else if (entrada->tipo == ENTRADA_TABLA) {
//             tabla = entrada->ptr.tabla;
//         } else {
//             log_error(loggerMemoria, "Entrada inválida en tabla de páginas");
//             free(pid_str);
//             return -1;
//         }

//         nivel_actual++;
//     }

//     log_error(loggerMemoria, "No se encontró el marco para la dirección lógica %d", direccion_logica);
//     free(pid_str);
//     return -1;
// }

// Es un obtener_marco "mejorado" que me tiro el chati, hay que ver bien como terminarlo.

void* leer_pagina_completa(int direccion_fisica) { // leemos la pagina creada
    // valida que la direccion fisica este dentro del rango de la memoria
    if (direccion_fisica < 0 || direccion_fisica >= config_memoria->tam_memoria) { // analiza que la direccion fisica este en el rango del tamaño de la memoria
        log_error(loggerMemoria, "Dirección física inválida: fuera de rango (%d)", direccion_fisica); // indica que esta fuera de dicho rango
        return NULL;
    }

    // valida que la direccion fisica este alineada al inicio de una página
    if (direccion_fisica % config_memoria->tam_pagina != 0) { //analiza que la dir fisica este dentro del rango del tamaño de la pagina mientras sea distinta de 0
        log_error(loggerMemoria, "Dirección física inválida: no está alineada al inicio de una página (%d)", direccion_fisica); // no esta dentro del rango del tam de pagina
        return NULL;
    }

    // Reservar memoria para el contenido de la pagina
    void* buffer = malloc(config_memoria->tam_pagina); 
    if (!buffer) { // si es distinto al valor que se reserva, no se le puede asignar (tambien podemos plantear buffer == NULL)
        log_error(loggerMemoria, "Error al asignar memoria para leer la página completa");
        return NULL; // este return indica que hubo un error al reservar memoria
    }

    // Sincronización para acceso a memoriaUsuario
    pthread_mutex_lock(&m_memoriaUsuario); // seccion critica, metemos un mutex para q no haya concurrencia
    memcpy(buffer, memoriaUsuario + direccion_fisica, config_memoria->tam_pagina); //toda la memoria que tenem,os en usuario la pasamos al buffer
    pthread_mutex_unlock(&m_memoriaUsuario); // cerramos el mutex

    log_info(loggerMemoria, "Página leída correctamente desde la dirección física: %d", direccion_fisica); // se leyo la pagina de 10!
    return buffer; // retorna un valor -- es el buffer con el contenido de la pagina leida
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

    pthread_mutex_lock(&m_memoriaUsuario); // seccion critica, metemos un mutex para q no haya concurrencia
    memcpy(memoriaUsuario + direccion_fisica, contenido, config_memoria->tam_pagina); // metemos el contenido a la memoria de usuario en la direccion fisica
    pthread_mutex_unlock(&m_memoriaUsuario); // cerramos el mutex

     // Mostrar primeros 16 bytes como vista del contenido (opcional)
     char vista[17];
     memcpy(vista, contenido, MIN(16, config_memoria->tam_pagina));
     vista[MIN(16, config_memoria->tam_pagina)] = '\0';
    // una recomendacion del chati, basicamente muestra los primeros 16 bytes del contenido como una vista de lo que se escribio en la pagina

    log_info(loggerMemoria, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %.16s", pid, direccion_fisica, vista);
}



// ### Acceso a tabla de páginas

// Vamos a responder con el número de marco correspondiente, para este paso hay que considerar dos valores de la configuración:

// - Niveles de tablas.
// - Retardo de acceso.

// Va a consistir en:

// 1. Ir tabla por tabla. Considerando:
//    1. El retraso por acceso a cada una. El retraso es en la solicitud a memoria, no en cada acceso a la tabla.
//    2. Actualizar el conteo de métricas. El conteno es por acceso a tabla (es decir, cada acceso a un nivel aumenta el contador) o es una acceso general?
// 2. Encontrar el frame correspondiente.
// 3. Devolverlo.


// ### Leer Página completa

// Vamos a devolver el contenido completo de la página.

// 1. Recibimos la dirección física dentro de la memoria de Usuario.
// 2. Verificamos que la dirección que recibimos coincide con el byte 0 de la página.
// 3. Obtenemos el contenido completo.
// 4. Devolvemos el contenido completo.

// ### Actualizar página completa

// Vamos a realizar una escritura sobre la página. Todo en memoria de Usuario.

// 1. Recibimos una dirección física.
// 2. Escribimos a partir del Byte 0.
// 3. Respondemos con OK.