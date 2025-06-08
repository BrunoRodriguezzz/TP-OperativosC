#include "memoria_instrucciones.h"

//funcion que recibe PID Y PC

// t_dictionary* diccionario_tabla_de_paginas_porPID; esto va
t_dictionary* diccionario_de_instrucciones_porPID;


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

    // Obtengo instrucciones
    char* path = crear_path_instrucciones(nombre_archivo);
    free(nombre_archivo);
    
    // Leemos el archivo y lo pasamos a una lista
    t_list* instrucciones = obtener_instrucciones(path);

 
    //creamos el proceso asignado al PID
    crear_proceso(pid, tamanio, instrucciones);
}

t_list* obtener_instrucciones(char* path) {
    FILE* archivo = fopen(path, "r");

    log_debug(loggerMemoria, "Abriendo archivo: %s", path);
    //Comprobar si el archivo existe
    if(archivo == NULL){
        log_error(loggerMemoria, "Error en la apertura del archivo: Error");
        free(path);
        return NULL;
    }

    char** cadena = NULL;
    size_t len = 0;      // Tamaño del buffer
    ssize_t read;        
    t_list* lista_de_instrucciones = list_create();

    while ((read = getline(cadena, &len, archivo)) != -1) { // Lee una linea del archivo de instrucciones.
        string_trim(cadena);  // Quita \n y espacios de extremos 
    }

    free(cadena);
    fclose(archivo);
    free(path);

    return lista_de_instrucciones;
}

void crear_proceso(int pid, int tamanio, t_list* instrucciones) {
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
    // free(pid_string);

    log_info(loggerMemoria, "Creacion de Proceso: PID: %d TAMANIO: %d", pid, tamanio);
}


char* crear_path_instrucciones(char* archivo_path) {
    char *path = string_new();
    string_append(&path, config_memoria->path_instrucciones);
    string_append(&path, archivo_path);
    return path;
}

void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones) {
    char *pid_en_string = string_itoa(pid);

    //log_warning(loggerMemoria, "Agregando lista de instrucciones para el PID %s", pid_en_string);
    dictionary_put(diccionario_de_instrucciones_porPID, pid_en_string, lista_de_instrucciones);
    free(pid_en_string);
}

// void crear_diccionario_tabla_de_paginas_porPID(){
//     diccionario_tabla_de_paginas_porPID = dictionary_create();
// }

void enviar_instruccion_a_cpu(int socket_cpu, int pid) { 
    int program_counter;
    int desplazamiento = 0;
    int size;

    void* buffer = recibir_buffer(&size, socket_cpu);

    //recibo el program_counter
    memcpy(&program_counter, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);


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

    t_list* parametros = list_get(lista_de_instrucciones, program_counter);
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INSTRUCCION;

    // Agregamos cada parámetro de la instrucción al paquete
    for (int i = 0; i < list_size(parametros); i++) {
        char* parametro = list_get(parametros, i);

        int tam_instruccion = strlen(parametro) + 1; 
        
        agregar_a_paquete(paquete, (void*)&tam_instruccion , sizeof(int)); // Agregar tamanio cada instrucción al paquete
        agregar_a_paquete(paquete, parametro, tam_instruccion); // Agregar instrucion cada instrucción al paquete
    }

    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);

    free(buffer);
    log_info(loggerMemoria, "Instrucción enviada al CPU (PID: %d, PC: %d)", pid, program_counter);
}

t_list* obtener_lista_instrucciones(int pid) {
    char *pid_en_string = string_itoa(pid);

    if(!dictionary_has_key(diccionario_de_instrucciones_porPID, pid_en_string)){
        log_error(loggerMemoria, "La key no se encuentra en el diccionario %i", pid);
        free(pid_en_string);
        return NULL;        
    }
    t_list* lista_de_instrucciones = dictionary_get(diccionario_de_instrucciones_porPID, pid_en_string);
    free(pid_en_string);
    //log_warning(loggerMemoria, "Obteniendo lista de instrucciones para el PID %i", pid);
    return lista_de_instrucciones;
}

void inicializar_metricas(t_metricas* metricas) {
    metricas->accesos_a_tablas = 0;
    metricas->instrucciones_solicitadas = 0;
    metricas->bajadas_swap = 0;
    metricas->subidas_mem = 0;
    metricas->lecturas_mem = 0;
    metricas->escrituras_mem = 0;
}