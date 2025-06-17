#include "dump.h"

int dump(t_proceso* proceso) {
    /*
    Vamos a realizar un Dump de un proceso:

    1. Tenemos que crear un nuevo archivo.
        1. Formato: `"<PID><TIMESTAMP>.dmp"`.
    2. Tiene que estar en la ruta definida por el archivo de configuración.
    2. Agregamos al archivo la memoria total reservada por el proceso.
    3. Agregamos al archivo todo el contenido en memoria del proceso. Asumo que se refiere a:
        1. Todo el contenido del `t_proceso`.
        2. Todas sus métricas.
        3. El contenido de las páginas que modifico?
    */

    char* rutaArchivo = generarRutaArchivoDump(proceso->PID);

    t_dump* contenidoDump = conseguirContenidoDump(proceso);

    int rta = guardarDumpEnArchivo(rutaArchivo, contenidoDump); // Guardo todo y reviso si salio bien.
    
    free(rutaArchivo); // Libero la memoria de la ruta del archivo
    list_destroy_and_destroy_elements(contenidoDump->contenido_memoria, free); // Destruyo la lista de contenido de memoria y libero la memoria de cada elemento
    // No libero el proceso ni las métricas porque el proceso no lo finalizamos.

    return rta; // Devuelvo la respuesta de si se pudo guardar el dump o no.
}

char* generarRutaArchivoDump(int pid) {
    char* timestamp = temporal_get_string_time(" - %Y/%m/%d-%H:%M:%S"); // Obtengo el timestamp actual en formato " - YYYY/MM/DD-HH:MM:SS"
    char* PID = string_itoa(pid); // Convierto el PID a string
    char* nombreArchivo = string_new(); // Creo un nuevo string vacío
    string_append(&nombreArchivo, PID); // Concateno el PID al nuevo string
    string_append(&nombreArchivo, timestamp); // Concateno el timestamp al nuevo string
    string_append(&nombreArchivo, ".dmp"); // Agrego la extensión .dmp al nombre del archivo
    char* rutaCompleta = string_from_format("%s/%s", config_memoria->dump_path, nombreArchivo); // Concateno la ruta de los dumps con el nombre del archivo
    free(nombreArchivo); // Libero la memoria del nombre del archivo sin la ruta
    free(PID); // Libero la memoria del PID convertido a string
    free(timestamp); // Libero la memoria del timestamp
    return rutaCompleta; // Devuelvo la ruta completa del archivo
}

t_dump* conseguirContenidoDump(t_proceso* proceso) {
    t_dump* dump = malloc(sizeof(t_dump)); // Reservo memoria para el dump
    dump->proceso = proceso; // Asigno el proceso al dump
    dump->nro_instrucciones = list_size(proceso->instrucciones); // Consigo el número de instrucciones del proceso

    char* pid = string_itoa(proceso->PID); // Convierto el PID a string
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricasProceso = dictionary_get(diccionario_de_metricas, pid); // Obtengo las métricas del proceso
    pthread_mutex_unlock(&m_diccionario_de_metricas);

    dump->metricas = metricasProceso; // Asigno las métricas al dump

    // Consigo el contenido de la memoria del proceso.
    
    // Consigo todas las páginas correspondientes al proceso.
    t_list* listaPaginas = obtenerPaginasProceso(proceso);
    // Consigo el contenido de esas página
    t_list* contenidoPaginas = obtenerContenido(listaPaginas);
    dump->contenido_memoria = contenidoPaginas; // Asigno el contenido de las páginas al dump

    free(pid);
    list_destroy_and_destroy_elements(listaPaginas, free); // Destruyo la lista de páginas y libero la memoria de cada página

    return dump; // Devuelvo el dump con el contenido del proceso
}

int guardarDumpEnArchivo(char* rutaArchivo, t_dump* contenidoDump) {
    FILE* archivo = fopen(rutaArchivo, "w"); // Abro el archivo en modo escritura
    if (archivo == NULL) {
        log_error(loggerMemoria, "Error al abrir el archivo de dump: %s", rutaArchivo);
        return -1; // Error al abrir el archivo
    }

    // Guardo el proceso.
    fwrite(&contenidoDump->proceso->PID, sizeof(int), 1, archivo); // Escribo el PID del proceso
    fwrite(&contenidoDump->proceso->tamanio, sizeof(int), 1, archivo); // Escribo el tamaño del proceso
    fwrite(&contenidoDump->nro_instrucciones, sizeof(int), 1, archivo); // Escribo el número de instrucciones del proceso
    for(int i = 0; i < list_size(contenidoDump->proceso->instrucciones); i++) {
        char* instruccion = list_get(contenidoDump->proceso->instrucciones, i);
        fwrite(instruccion, sizeof(char), strlen(instruccion) + 1, archivo); // Escribo cada instrucción del proceso
    }

    // Guardo las métricas del proceso.
    fwrite(contenidoDump->metricas, sizeof(t_metricas), 1, archivo); // Escribo las métricas del proceso

    // Guardo el contenido de la memoria del proceso.
    for(int i = 0; i < list_size(contenidoDump->contenido_memoria); i++) {
        void* contenido = list_get(contenidoDump->contenido_memoria, i);
        fwrite(contenido, config_memoria->tam_pagina, 1, archivo); // Escribo cada contenido de memoria del proceso
    }


    fclose(archivo); // Cierro el archivo
    log_debug(loggerMemoria, "Dump guardado correctamente en: %s", rutaArchivo);
    
    return 1; // Éxito al guardar el dump
}