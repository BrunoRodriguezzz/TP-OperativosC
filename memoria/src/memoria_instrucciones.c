#include "memoria_instrucciones.h"

//funcion que recibe PID Y PC

//t_dictionary* diccionario_de_instrucciones_porPID;


void leer_archivo(int socket_kernel){  // lee el archivo y crea un diccionario de listas con pid como key
    t_list* datos = recibir_paquete(socket_kernel);
    
    if(list_size(datos) < 3) {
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

    log_debug(loggerMemoria, "PID: %d - Tamaño: %d - Archivo: %s", pid, tamanio, nombre_archivo);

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
    
    //creamos el proceso asignado al PID
    t_proceso* proceso = crear_proceso(pid, tamanio, instrucciones);

    // Creamos la tabla de páginas para el proceso
    tabla_paginas_crear(proceso);
}

t_list* obtener_instrucciones(char* path) {
    FILE* archivo = fopen(path, "r");

    log_debug(loggerMemoria, "Abriendo archivo: %s", path);

    if (archivo == NULL) {
        log_error(loggerMemoria, "Error en la apertura del archivo: Error");
        free(path);
        return NULL;
    }

    char* cadena = NULL;
    size_t len = 0;
    ssize_t read;

    t_list* lista_de_instrucciones = list_create();

    while ((read = getline(&cadena, &len, archivo)) != -1) {
        string_trim(&cadena); // Quita espacios y saltos de línea
        list_add(lista_de_instrucciones, strdup(cadena));
    }

    free(cadena);
    fclose(archivo);
    free(path);

    return lista_de_instrucciones;
}


t_proceso* crear_proceso(int pid, int tamanio, t_list* instrucciones) {
    char* pid_string=string_itoa(pid); // Nuestra Key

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

    log_info(loggerMemoria, "Creacion de Proceso: PID: %d TAMANIO: %d", pid, tamanio);

    return nuevo_proceso;
}


char* crear_path_instrucciones(char* archivo_path) {
    char *path = string_new();
    string_append(&path, config_memoria->path_instrucciones);
    string_append(&path, archivo_path);
    return path;
}

// void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones) {
//     char *pid_en_string = string_itoa(pid);

//     //log_warning(loggerMemoria, "Agregando lista de instrucciones para el PID %s", pid_en_string);
//     dictionary_put(diccionario_de_instrucciones_porPID, pid_en_string, lista_de_instrucciones);
//     free(pid_en_string);
// }


void enviar_instruccion_a_cpu(int socket_cpu, pcb* PCB) { 
    int program_counter = PCB->PC;
    int pid = PCB->PID;

    log_debug(loggerMemoria, "Buscando instruccion");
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

    if(instruccion == NULL){
        log_error(loggerMemoria, "Instruccion en PC %d del PID %d es NULL", program_counter, pid);
        
    }

    int tam_instruccion = strlen(instruccion) + 1; //por el /0 del final

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INSTRUCCION;
    agregar_a_paquete(paquete, (void*)&tam_instruccion, sizeof(int));
    agregar_a_paquete(paquete, instruccion, tam_instruccion);
    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);

    log_debug(loggerMemoria, "Instrucción enviada al CPU (PID: %d, PC: %d)", pid, program_counter);
}

t_list* obtener_lista_instrucciones(int pid) {
    char *pid_en_string = string_itoa(pid);

    if(!dictionary_has_key(diccionario_de_procesos, pid_en_string)){
        log_error(loggerMemoria, "La key no se encuentra en el diccionario %i", pid);
        return NULL;        
    }
    
    t_proceso* proceso = dictionary_get(diccionario_de_procesos, pid_en_string);

    //t_list* lista_de_instrucciones = dictionary_get(diccionario_de_instrucciones_porPID, pid_en_string);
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