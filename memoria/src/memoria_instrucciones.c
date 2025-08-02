#include "memoria_instrucciones.h"

//funcion que recibe PID Y PC

//t_dictionary* diccionario_de_instrucciones_porPID;

void iniciar_proceso(int socket_kernel){  // Inicia el proceso creandolo dentro de memoria (incluye su tabla de página) y actualiza el tamaño disponible
    t_list* datos = recibir_paquete(socket_kernel);
    
    if(list_size(datos) < 3) { // Son tres datos necesarios: tamaño, PID y la ruta al archivo
        log_error(loggerMemoria, "Error: No se recibieron suficientes datos para PID, tamanio y nombre del archivo.");
        list_destroy(datos);
        return;
    }

    // Obtengo valores.
    int tamanio;
    int pid;
    char* nombre_archivo = strdup(list_get(datos, 1));
    memcpy(&tamanio, list_get(datos, 0), sizeof(int));
    memcpy(&pid, list_get(datos, 2), sizeof(int));

    list_destroy_and_destroy_elements(datos, free);

    // Reduzco el tamaño de páginas disponibles
    pthread_mutex_lock(&m_paginasDisponibles);
    paginasDisponibles -= calcular_numero_paginas(tamanio);
    pthread_mutex_unlock(&m_paginasDisponibles);

    // Obtengo instrucciones
    char* path = crear_path_instrucciones(nombre_archivo);
    free(nombre_archivo);
    
    // Leemos el archivo y lo pasamos a una lista
    t_list* instrucciones = obtener_instrucciones(path);
    
    // Creamos el proceso asignado al PID
    t_proceso* proceso = crear_proceso(pid, tamanio, instrucciones);

    // Creamos la tabla de páginas para el proceso
    tabla_paginas_crear(proceso);

    // Avisamos a Kernel que terminamos
    int rta = 1;
    send(socket_kernel, &rta, sizeof(int), 0);
}

t_list* obtener_instrucciones(char* path) {
    FILE* archivo = fopen(path, "r");

    if (archivo == NULL) {
        log_error(loggerMemoria, "Error en la apertura del archivo");
        free(path);
        return NULL;
    }

    char* cadena = NULL;
    size_t len = 0;
    ssize_t read;

    t_list* lista_de_instrucciones = list_create();

    while ((read = getline(&cadena, &len, archivo)) != -1) {
        char* copia = strdup(cadena);      // Copiá la línea actual
        string_trim(&copia);               // Trimmeá la copia (modifica el puntero de la copia)
        list_add(lista_de_instrucciones, copia); // Agregá la copia trimmeada
    }
    

    free(cadena);
    fclose(archivo);
    free(path);

    return lista_de_instrucciones;
}



t_proceso* crear_proceso(int pid, int tamanio, t_list* instrucciones) { // Crea el proceso
    char* pid_string = string_itoa(pid); // Nuestra Key

    // Creamos el proceso
    t_proceso* nuevo_proceso = malloc(sizeof(t_proceso));
    nuevo_proceso->PID = pid;
    nuevo_proceso->tamanio = tamanio;
    nuevo_proceso->instrucciones = instrucciones;

    dictionary_put(diccionario_de_procesos, pid_string, nuevo_proceso);

    // Creamos sus métricas correspondientes
    t_metricas* nuevas_metricas = malloc(sizeof(t_metricas));
    inicializar_metricas(nuevas_metricas);
    dictionary_put(diccionario_de_metricas, pid_string, nuevas_metricas);

    log_info(loggerMemoria, "## PID: %d - Proceso Creado - Tamaño: %d", pid, tamanio);

    return nuevo_proceso;
}


char* crear_path_instrucciones(char* archivo_path) {
    char *path = string_new();
    string_append(&path, config_memoria->path_instrucciones);
    string_append(&path, archivo_path);
    return path;
}

void enviar_instruccion_a_cpu(int socket_cpu, pcb* PCB) { 
    int program_counter = PCB->PC;
    int pid = PCB->PID;

    //lista de instrucciones del proceso
    t_list* lista_de_instrucciones = obtener_lista_instrucciones(pid);

    if (lista_de_instrucciones == NULL) { 
        log_error(loggerMemoria, "No se encontró la lista de instrucciones para el PID %i", pid);
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = INSTRUCCION;
        int error = -1;
        agregar_a_paquete(paquete, &error, sizeof(int));
        enviar_paquete(paquete, socket_cpu);
        eliminar_paquete(paquete);
        return;
    }

    if(program_counter < 0 || program_counter >= list_size(lista_de_instrucciones)){
        log_error(loggerMemoria, "PC %d fuera de rango para el PID %d", program_counter, pid);
        return;
    }

    char* instruccion = list_get(lista_de_instrucciones, program_counter);

    log_info(loggerMemoria, "## PID: %d - Obtener instrucción: PC: %d - Instruccion %s", pid, program_counter, instruccion);

    if(instruccion == NULL){
        log_error(loggerMemoria, "Instruccion en PC %d del PID %d es NULL", program_counter, pid);
    }

    int tam_instruccion = strlen(instruccion) + 1; //TODO Revisar

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INSTRUCCION;
    agregar_a_paquete(paquete, (void*)&tam_instruccion, sizeof(int));
    agregar_a_paquete(paquete, instruccion, tam_instruccion);
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);

    // Actualizo las métricas -> hubo un pedido de intrucción
    // Consigo las métricas del proceso:
    char* pid_string = string_itoa(pid);
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas_del_proceso = dictionary_get(diccionario_de_metricas, pid_string);
    metricas_del_proceso->instrucciones_solicitadas += 1;
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    free(pid_string);
}

t_list* obtener_lista_instrucciones(int pid) {
    char* pid_en_string = string_itoa(pid);

    if(!dictionary_has_key(diccionario_de_procesos, pid_en_string)){
        log_error(loggerMemoria, "La key no se encuentra en el diccionario %i", pid);
        return NULL;        
    }
    
    t_proceso* proceso = dictionary_get(diccionario_de_procesos, pid_en_string);

    free(pid_en_string);
    return proceso->instrucciones;
}

void inicializar_metricas(t_metricas* metricas) {
    metricas->accesos_a_tablas = 0;
    metricas->instrucciones_solicitadas = 0;
    metricas->bajadas_swap = 0;
    metricas->subidas_mem = 0;
    metricas->lecturas_mem = 0;
    metricas->escrituras_mem = 0;
}

int realizar_swap(int pid) {
    char* pid_string = string_itoa(pid);
    // Primero consigo el proceso por PID
    pthread_mutex_lock(&m_diccionario_de_procesos);
    t_proceso* proceso = dictionary_get(diccionario_de_procesos, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_procesos);

    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    metricas->bajadas_swap += 1; // Actualizo las métricas de bajadas a swap
    pthread_mutex_unlock(&m_diccionario_de_metricas);

    int rta = swap_in(proceso); // Realizamos el swap del proceso.
    free(pid_string);
    return rta; // Retorna 1 si salio bien, -1 si hubo error.
}

int terminar_proceso(int pid) {
    // Consigo el proceso por PID
    log_debug(loggerMemoria, "Terminando proceso con PID %d", pid);
    char* pid_string = string_itoa(pid);
    pthread_mutex_lock(&m_diccionario_de_procesos);
    t_proceso* proceso = dictionary_get(diccionario_de_procesos, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_procesos);

    if (proceso == NULL) {
        log_error(loggerMemoria, "No se encontró el proceso con PID %d", pid);
        free(pid_string);
        return -1; // Error al intentar terminar el proceso
    }

    // Tengo que mostrar las estadísticas del proceso
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    if (metricas == NULL) {
        log_error(loggerMemoria, "No se encontraron métricas para el proceso con PID %d", pid);
        pthread_mutex_unlock(&m_diccionario_de_metricas);
        free(pid_string);
        return -1; // Error al intentar terminar el proceso
    }
    log_info(loggerMemoria, "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d", proceso->PID, metricas->accesos_a_tablas, metricas->instrucciones_solicitadas, metricas->bajadas_swap, metricas->subidas_mem, metricas->lecturas_mem, metricas->escrituras_mem);
    pthread_mutex_unlock(&m_diccionario_de_metricas);

    t_list* marcos = obtenerPaginasProceso(proceso);

    if(marcos != NULL) {
        marcar_como_libre_bitmap(marcos); // ! Revisar posible condición de carrera
        list_destroy(marcos);
    }
    else {
        log_error(loggerMemoria, "Error al obtener las páginas del proceso %d para liberar marcos", proceso->PID);
    }

    pthread_mutex_lock(&m_paginasDisponibles);
    paginasDisponibles += calcular_numero_paginas(proceso->tamanio); // Actualizo las páginas disponibles
    pthread_mutex_unlock(&m_paginasDisponibles);

    pthread_mutex_lock(&m_diccionario_de_procesos);
    dictionary_remove_and_destroy(diccionario_de_procesos, pid_string, (void*) destruir_proceso);
    pthread_mutex_unlock(&m_diccionario_de_procesos);
    
    pthread_mutex_lock(&m_diccionario_de_metricas);
    dictionary_remove_and_destroy(diccionario_de_metricas, pid_string, free);
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    dictionary_remove_and_destroy(diccionario_de_paginas_por_proceso, pid_string, destruir_tabla_wrapper);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);

    free(pid_string);
    return 1;
}

void destruir_tabla_wrapper(void* tabla) {
    if(tabla != NULL) {
        destruir_tabla((t_tabla*)tabla);
    }
}

void manejar_write_memoria(int socket_cliente) {
    t_list* parametros = recibir_paquete(socket_cliente);
    int pid = *(int*) list_get(parametros, 0);
    int direccion_fisica = *(int*) list_get(parametros, 1);
    int tamanio = *(int*) list_get(parametros, 2);
    char* datos = list_get(parametros, 3);

    if(direccion_fisica < 0 || tamanio > config_memoria->tam_pagina) { // Validación de parámetros
        log_error(loggerMemoria, "Error: Dirección física %d o tamaño %d inválidos para PID %d", direccion_fisica, tamanio, pid);
        int error = -1; // Error de escritura
        send(socket_cliente, &error, sizeof(int), 0);
        list_destroy_and_destroy_elements(parametros, free);
        return;
    }
    

    pthread_mutex_lock(&m_memoria_usuario); // Sección crítica para evitar concurrencia
    memcpy(memoriaUsuario + direccion_fisica, datos, tamanio); 
    pthread_mutex_unlock(&m_memoria_usuario); // Cerramos el mutex

    log_info(loggerMemoria, "## PID: %d - Escritura - Dir. Física: %d - Valor: %s", pid, direccion_fisica, datos);

    int ok = 1;
    send(socket_cliente, &ok, sizeof(int), 0);

    list_destroy_and_destroy_elements(parametros, free);
    char* pid_string = string_itoa(pid); 

    // Actualizo las métricas -> hubo una escritura en memoria
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    if(metricas != NULL) {
        metricas->escrituras_mem++;
    }
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    free(pid_string);
}

void manejar_read_memoria(int socket_cliente) {
    t_list* parametros = recibir_paquete(socket_cliente);
    int pid = *(int*) list_get(parametros, 0);
    int direccion_fisica = *(int*) list_get(parametros, 1);
    int tamanio = *(int*) list_get(parametros, 2);

    if(direccion_fisica < 0 || tamanio > config_memoria->tam_pagina) {
        log_error(loggerMemoria, "Error: Dirección física %d o tamaño %d inválidos para PID %d", direccion_fisica, tamanio, pid);
        int error = -1; // Error de escritura
        send(socket_cliente, &error, sizeof(int), 0);
        list_destroy_and_destroy_elements(parametros, free);
        return;
    }

    char* datos = malloc(tamanio);
    pthread_mutex_lock(&m_memoria_usuario);
    memcpy(datos, memoriaUsuario + direccion_fisica, tamanio);
    pthread_mutex_unlock(&m_memoria_usuario);
    log_info(loggerMemoria, "## PID: %d - Lectura - Dir. Física: %d - Valor: %s", pid, direccion_fisica, datos); // CACONA

    // Enviamos todo dentro de un paquete
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_RTA_READ;
    
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    agregar_a_paquete(paquete, datos, tamanio);
    
    enviar_paquete(paquete, socket_cliente);
    eliminar_paquete(paquete);
    
    free(datos);
    list_destroy_and_destroy_elements(parametros, free);
    
    // Actualizo las métricas -> hubo una lectura en memoria
    char* pid_string = string_itoa(pid); // Convertimos el PID a string para usarlo como key
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    metricas->lecturas_mem++;
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    free(pid_string);
}

int realizar_dump(int pid) {
    // Consigo el proceso por PID
    char* pid_string = string_itoa(pid);
    t_proceso* proceso = dictionary_get(diccionario_de_procesos, pid_string);

    if (proceso == NULL) {
        log_error(loggerMemoria, "No se encontró el proceso con PID %d para realizar el dump", pid);
        return -1; // Error al encontrar el proceso
    }
    free(pid_string);
    return dump(proceso); // Realizo el dump del proceso
}

void enviarDatosCPU(int socket_cpu) {
    // Conseguir los datos.
    int entradas = config_memoria->entradas_por_tabla; // Cantidad de entradas por tabla
    int tamanio_pagina = config_memoria->tam_pagina; // Tamaño de la página
    int cant_niveles = config_memoria->cant_niveles;

    // Armo paquete
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDOS_DE_CPU;
    agregar_a_paquete(paquete, &entradas, sizeof(int));
    agregar_a_paquete(paquete, &tamanio_pagina, sizeof(int));
    agregar_a_paquete(paquete, &cant_niveles, sizeof(int));
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);

   // log_debug(loggerMemoria, "Enviando cantidad de entradas a CPU: %d, tamanio de paginas: %d, cantidad de niveles: %d", entradas, tamanio_pagina, cant_niveles);
}


void enviarEntradasCPU(int socket_cpu) {
    // Conseguir los datos.
    int entradas = config_memoria->entradas_por_tabla; // Cantidad de entradas por tabla
    int tamanio_pagina = config_memoria->tam_pagina; // Tamaño de la página

    // Armo paquete
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_CANT_ENTRADAS_A_TABLA;
    agregar_a_paquete(paquete, &entradas, sizeof(int));
    agregar_a_paquete(paquete, &tamanio_pagina, sizeof(int));
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);
}


int procesarPedidoFrame(t_list* infoFrame) {
    int pid = *(int*) list_remove(infoFrame, 0);
    
    char* pid_string = string_itoa(pid);
    pthread_mutex_lock(&m_diccionario_de_procesos);
    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_procesos);

    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    if (metricas != NULL) {
        metricas->accesos_a_tablas += config_memoria->cant_niveles; // Incrementamos los accesos por cada tabla --> Es lo mismo que la cantidad de niveles
    }
    pthread_mutex_unlock(&m_diccionario_de_metricas);
    
    if(tabla == NULL) {
        log_error(loggerMemoria, "No se encontró la tabla de páginas para el PID %d", pid);
        free(pid_string);
        return -1; // Error al encontrar la tabla
    }
    free(pid_string);

    return conseguirFrame(tabla, infoFrame);
}