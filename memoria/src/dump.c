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

    if(contenidoDump == NULL) {
        log_error(loggerMemoria, "Error al conseguir el contenido del dump para el proceso con PID %d", proceso->PID);
        free(rutaArchivo); // Liberar la memoria de la ruta del archivo
        return -1; // Error al intentar hacer dump
    }

    int rta = guardarDumpEnArchivo(rutaArchivo, contenidoDump); // Guardo todo y reviso si salio bien.
    
    free(rutaArchivo); // Libero la memoria de la ruta del archivo
    list_destroy_and_destroy_elements(contenidoDump->contenido_memoria, free); // Destruyo la lista de contenido de memoria y libero la memoria de cada elemento
    free(contenidoDump);
    // No libero el proceso ni las métricas porque el proceso no lo finalizamos.

    return rta; // Devuelvo la respuesta de si se pudo guardar el dump o no.
}

char* generar_timestamp_manual() {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char* buffer = malloc(20); // YYYY-MM-DD_HH-MM-SS + null
    strftime(buffer, 20, "%Y-%m-%d_%H-%M-%S", t);
    return buffer;
}


char* generarRutaArchivoDump(int pid) {
    // 1) Timestamp con guiones y sin barras
    char* timestamp = generar_timestamp_manual();
    
    // 2) Convertir PID a string
    char* pid_str = string_itoa(pid);

    // 3) Construir la ruta completa (nota: si dump_path termina en "/", queda una sola)
    //    Quedaría algo como "/home/.../dump_files/123-2025-06-28_16-05-30.dmp"
    char* rutaCompleta = string_from_format(
        "%s%s-%s.dmp",
        config_memoria->dump_path,
        pid_str,
        timestamp
    );

    // 4) Liberar memoria intermedia
    free(timestamp);
    free(pid_str);

    return rutaCompleta;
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

    if(listaPaginas == NULL) { // No encontré páginas para el proceso
        log_error(loggerMemoria, "No se encontraron páginas para el proceso con PID %d", proceso->PID);
        free(pid);
        free(dump);
        return NULL; // Error al intentar hacer dump
    }

    // Consigo el contenido de esas página
    t_list* contenidoPaginas = obtenerContenido(listaPaginas);
    dump->contenido_memoria = contenidoPaginas; // Asigno el contenido de las páginas al dump

    free(pid);
    list_destroy(listaPaginas); // Destruyo la lista de páginas y libero la memoria de cada página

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
    
    return 1; // Éxito al guardar el dump
}