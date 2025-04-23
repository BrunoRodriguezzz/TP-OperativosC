#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>

//funcion que recibe PID Y PC

void leer_archivo(int socket_kernel){  // lee el archivo y crea un diccionario de listas con pid como key
    int pid;
    int pc;
    int desplazamiento = 0;
    int size, tam;   
    void * buffer = recibir_buffer(&size, socket_kernel);

// recibimos el PID
    memcpy(&pid, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);
//recibimos el PC
    memcpy(&pc, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    memcpy(&tam, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    // Recibimos el nombre del archivo:
    char* archivo_path = malloc(tam + 1);
    memcpy(archivo_path, buffer + desplazamiento, tam);
    archivo_path[tam] = '\0'; // Añadir el terminador nulo
    log_info(logger, "Nombre del archivo recibido: %s", archivo_path);
    free(buffer);
    //creamos el proceso asignado al PID
    crear_proceso(pid);

    char* path = crear_path_instrucciones(archivo_path);
    free(archivo_path);

    FILE *archivo = fopen(path, "r");

    log_info(logger, "Abriendo archivo: %s", path);
    //Comprobar si el archivo existe
    if(archivo == NULL){
        log_error(logger, "Error en la apertura del archivo: Error");
        free(path);
        return;
    }

    char *cadena = NULL;
    char **parametros = NULL;
    size_t len = 0;      // Tamaño del buffer
    size_t read;        
    t_list *lista_de_instrucciones = list_create();
    t_list *parametros_instruccion;

    // leemos el archivo y lo pasamos a una lista
    while ((read = getline(&cadena, &len, archivo)) != -1) { // && pc != -1
        parametros = string_split(cadena, " "); //separamos los parametros
        parametros_instruccion = list_create();

        for (int i = 0; parametros[i] != NULL; i++) {
            list_add(parametros_instruccion, strdup(parametros[i])); // Duplicar la cadena
        }
        
        list_add(lista_de_instrucciones, parametros_instruccion);

        // Liberar la memoria de `parametros`
        for (int i = 0; parametros[i] != NULL; i++) {
            free(parametros[i]);
        }

        free(parametros);
    }

    agregar_a_diccionario_instrucciones(pid, lista_de_instrucciones);

    free(cadena);
    free(path);
    fclose(archivo);

}

//enviar a cpu 

void crear_proceso(int pid){
    //Creamos una nueva tabla de páginas
    t_list* tabla_de_paginas = list_create();

    // Agregar la tabla de páginas al diccionario
    char* pid_string=string_itoa(pid);

    dictionary_put(diccionario_tabla_de_paginas_porPID, pid_string, tabla_de_paginas);
    free(pid_string);

    log_info(logger, "Creacion de Tabla de Paginas: PID: %i - Tamanio: %i", pid, list_size(tabla_de_paginas));
}


char* crear_path_instrucciones(char* archivo_path) {
    char *path = string_new();
    string_append(&path, config_memoria->path_instrucciones);
    string_append(&path, archivo_path);
    
    if (string_contains(path, "./")) {                // buffer/    --->     ./buffer/
        char *buffer = malloc(100 * sizeof(char));
        getcwd(buffer, 100);
        string_append(&buffer, "/");
        char *old_path = path;
        path = string_replace(path, "./", buffer);
        free(old_path);
        free(buffer);
    } else if (string_contains(path, "~/")) {
        char *old_path = path;
        path = string_replace(path, "~/", "/home/utnso/"); //MUYBIEN 10!

        free(old_path);
    }

    return path;
}

void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones) {
    char *pid_en_string = string_itoa(pid);

    //log_warning(logger, "Agregando lista de instrucciones para el PID %s", pid_en_string);
    dictionary_put(diccionario_de_instrucciones_porPID, pid_en_string, lista_de_instrucciones);
    free(pid_en_string);
}

void crear_diccionario_tabla_de_paginas_porPID(){
    diccionario_tabla_de_paginas_porPID = dictionary_create();
}


//ACA ENVIAMOS LA INSTRUCCION A CPU, MEDIANTE PAQUETES :3   

void enviar_lista_instrucciones_a_cpu(int socket_cpu, int pid) {
    t_list* lista = obtener_lista_instrucciones(pid);

    if (lista == NULL) {
        log_error(logger, "No se encontró la lista de instrucciones para el PID %i", pid);
        t_paquete* paquete = crear_paquete(INSTRUCCION);
        int error = -1;
        agregar_a_paquete(paquete, &error, sizeof(int));
        enviar_paquete(paquete, socket_cpu);
        eliminar_paquete(paquete);
        return;
    }

    t_paquete* paquete = crear_paquete(INSTRUCCION);

    // Recorrer la lista y convertir cada instrucción en un string único
    for (int i = 0; i < list_size(lista); i++) {
        t_list* parametros = list_get(lista, i);

        // Unir los parámetros en un string tipo: "WRITE 0 hola"
        char* instruccion = string_new();

        for (int j = 0; j < list_size(parametros); j++) {
            char* param = list_get(parametros, j);
            string_append(&instruccion, param);
            if (j < list_size(parametros) - 1)
                string_append(&instruccion, " ");
        }

        agregar_a_paquete(paquete, instruccion, strlen(instruccion) + 1);
        free(instruccion);
    }

    enviar_paquete(paquete, socket_cpu);
    eliminar_paquete(paquete);

    log_info(logger, "Se envió lista de instrucciones completa al CPU (PID: %d)", pid);

}

// void enviar_lista_instrucciones_a_cpu(int socket_cpu, int pid)(int socket_cpu) {

//     int pid;
//     int pc;
//     int desplazamiento = 0;
//     int size; 

//     void *buffer = recibir_buffer(&size, socket_cpu);

//     memcpy(&pid, buffer + desplazamiento, sizeof(int));
//     desplazamiento += sizeof(int);

//     memcpy(&pc, buffer + desplazamiento, sizeof(int));
//     desplazamiento += sizeof(int);

//     //recibir_pc(socket_cpu, &pc, &pid);

//     //log_info(logger, "Recibiendo program counter %i para el PID %i", pc, pid);

//     t_list* lista_de_instrucciones = obtener_lista_instrucciones(pid);

//     if(lista_de_instrucciones == NULL){
//         log_error(logger, "No se encontró la lista de instrucciones para el PID %i", pid);
//         t_paquete *paquete = crear_paquete(INSTRUCCION);
//         int error = -1;
//         agregar_a_paquete(paquete, &error, sizeof(int));
//         enviar_paquete(paquete, socket_cpu);
//         eliminar_paquete(paquete);
//         free(buffer);
//         return;
//     }

//     t_paquete *paquete = crear_paquete(INSTRUCCION);
//     t_list *parametros = list_get(lista_de_instrucciones, pc);

//     for(int i = 0; i < list_size(parametros); i++){
//         char *parametro = list_get(parametros, i);
//         agregar_a_paquete_string(paquete, parametro, strlen(parametro) + 1);
//     }

//     enviar_paquete(paquete, socket_cpu);
//     eliminar_paquete(paquete);

//     free(buffer);
// }

void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones) {
    char *pid_en_string = string_itoa(pid);

    //log_warning(logger, "Agregando lista de instrucciones para el PID %s", pid_en_string);
    dictionary_put(diccionario_de_instrucciones_porPID, pid_en_string, lista_de_instrucciones);
    free(pid_en_string);
}

t_list* obtener_lista_instrucciones(int pid) {
    char *pid_en_string = string_itoa(pid);

    if(!dictionary_has_key(diccionario_de_instrucciones_porPID, pid_en_string)){
        log_error(logger, "La key no se encuentra en el diccionario %i", pid);
        free(pid_en_string);
        return NULL;        
    }
    t_list* lista_de_instrucciones = dictionary_get(diccionario_de_instrucciones_porPID, pid_en_string);
    free(pid_en_string);
    //log_warning(logger, "Obteniendo lista de instrucciones para el PID %i", pid);
    return lista_de_instrucciones;
}       