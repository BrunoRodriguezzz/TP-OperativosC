#include "swap.h"

// Hay que definir como vamos a guardar información sobre donde están guardados la información en la archivo.

int swap_in(t_proceso* proceso) { // Retorna -1 si hubo error y 1 si salio todo bien.
    /*
    Swapear el proceso implica:

    1) Obtener la información que vamos a guardar en el archivo:
        1) Esto consiste en la información en los marcos de la páginas del proceso (leer ese void* memoriaUsuario), por lo tanto
        2) Tenemos que obtener todas las páginas de ese proceso
        3) Tenemos que ir a los marcos correspondientes para leer la información que guarda.
    2) Tenemos que encontrar una forma de saber: -> Para después guardarlo ahi
        1) Que archivos están guardados
        2) Hasta donde tenemos que leer
    3) Metemos todo al archivo --> Siempre guardamos por página por lo tanto guardamos el mismo tamaño (el de la pag) de forma contigua.
    4) Una vez que tenemos la información podemos destruir la tabla
    5) Marcar como libres esos marcos
    */

    // Consigo todas las páginas correspondientes al proceso.
    char* pid_string = string_itoa(proceso->PID);
    t_list* listaPaginas = obtenerPaginasProceso(proceso); // Consigue todos los marcos del proceso

    if(listaPaginas == NULL) { // No hay páginas para el proceso
        log_error(loggerMemoria, "No se encontraron páginas para el proceso con PID %d", proceso->PID);
        free(pid_string); // Liberar la cadena de PID
        return -1; // Error al intentar hacer swap_in
    }

    int cantidad_paginas = list_size(listaPaginas);

    // Consigo el contenido de esas página
    t_list* contenidoPaginas = obtenerContenido(listaPaginas);

    if(!list_is_empty(contenidoPaginas)) { // Hay contenido que guardar.
        // Abro el archivo
        FILE* archivo = fopen(config_memoria->path_swap, "r+b");
        if (!archivo) {
            archivo = fopen(config_memoria->path_swap, "w+b"); // Crear si no existe
        }

        // Me muevo al final del archivo y guardo la posición para después poder leeron 
        fseek(archivo, 0, SEEK_END);
        long offset = ftell(archivo);

        // Creo el registro;

        crear_r_swap(proceso->PID, cantidad_paginas, offset);

        // Voy guardando cada uno de los void* que fui leyendoK);
        for (int i = 0; i < cantidad_paginas; i++){
            void* informacion = list_get(contenidoPaginas, i);
            //fwrite(informacion, config_memoria->tam_pagina, 1, archivo);
            if (fwrite(informacion, config_memoria->tam_pagina, 1, archivo) != 1) {
                log_error(loggerMemoria, "Error al escribir en el archivo de swap para el PID %d", proceso->PID);
                fclose(archivo);
                return -1;
            }
        }

        fclose(archivo); // Cierro el archivo.
    }
    else { // No había páginas -> No hay información -> PROBLEMA
        log_error(loggerMemoria, "El proceso no tenia páginas");
        return -1; // Error al intentar hacer swap_in
    }

    // Libero los elementos que ya no vayan a ser usados.

    marcar_como_libre_bitmap(listaPaginas);
    pthread_mutex_lock(&m_paginasDisponibles);
    paginasDisponibles += cantidad_paginas; // Actualizo las páginas disponibles
    pthread_mutex_unlock(&m_paginasDisponibles);

    // Libero las lista de páginas
    //list_destroy_and_destroy_elements(listaPaginas, free);
    list_destroy(listaPaginas);

    // Como ese contenido se copia (no es el espacio original) es necesario liberar la memoria de los contenidos.
    list_destroy_and_destroy_elements(contenidoPaginas, free); 

    t_tabla* tabla = dictionary_remove(diccionario_de_paginas_por_proceso, pid_string);
    
    if (!tabla) {
        log_error(loggerMemoria, "Swap_in: no había tabla para PID %s", pid_string);
        free(pid_string);
        return -1;
    }

    destruir_tabla(tabla); 
    free(pid_string);
    return 1; // Salio bien.
}

// void crear_r_swap(int pid, int cant_pag, int SEEK) { // Crea el registo
//     t_registro_swap* nuevo_registro = malloc(sizeof(t_registro_swap));

//     nuevo_registro->PID = pid;
//     nuevo_registro->numero_paginas = cant_pag;
//     nuevo_registro->offset = SEEK;

//     char* pid_string = string_itoa(pid);
//     pthread_mutex_lock(&m_diccionario_de_registro_de_swap);
//     dictionary_put(diccionario_de_registro_de_swap, pid_string, nuevo_registro); // TODO: Usar mutex.
//     pthread_mutex_unlock(&m_diccionario_de_registro_de_swap);
    
//     free(pid_string); // Liberar la cadena de PID
    
// }

void crear_r_swap(int pid, int cant_pag, int SEEK) {
    char* pid_string = string_itoa(pid);

    pthread_mutex_lock(&m_diccionario_de_registro_de_swap);

    // Validación: evitar sobrescribir un registro existente
    if (dictionary_has_key(diccionario_de_registro_de_swap, pid_string)) {
        log_warning(loggerMemoria, "Ya existe un registro de swap para el PID %d. No se sobrescribe.", pid);
        pthread_mutex_unlock(&m_diccionario_de_registro_de_swap);
        free(pid_string);
        return;
    }

    // Crear y guardar el nuevo registro
    t_registro_swap* nuevo_registro = malloc(sizeof(t_registro_swap));
    nuevo_registro->PID = pid;
    nuevo_registro->numero_paginas = cant_pag;
    nuevo_registro->offset = SEEK;

    dictionary_put(diccionario_de_registro_de_swap, pid_string, nuevo_registro);

    pthread_mutex_unlock(&m_diccionario_de_registro_de_swap);
}

int swap_out(int pid) {
    /*
    Consiste en traer de vuelta un proceso que se encuentra en el swap al espacio de memoria de usuario.
    Esto implica:
    1) Obtener el registro de swap del PID
        1) Verificar que el pid que queremos traer de nuevo entre en el tamaño de memoria de usario disponible
    2) Abrir el archivo de swap
    3) Leer la información del registro de swap
    4) Volver a generar la tabla de páginas del proceso
    5) Marcar como ocupadas las páginas que se leyeron
    6) Cargar en la memoria de usuario la información que se leyó del swap
    7) Actualizar las métricas del proceso
    8) Liberar los recursos utilizados
    */

    // Obtenengo el registro de swap del PID --> 1)
    char* pid_string = string_itoa(pid);
    t_registro_swap* registro = dictionary_remove(diccionario_de_registro_de_swap, pid_string);

    if (registro == NULL) { // El registro estaba vacio :(
        log_error(loggerMemoria, "No se encontró el registro de swap para el PID %d", pid);
        free(pid_string);
        return -1;
    }
    if (registro->numero_paginas > paginasDisponibles) { // Estoy tratando de traer más páginas de las que tengo disponibles --> 1.1)
        log_error(loggerMemoria, "No hay suficiente memoria disponible para traer de vuelta el proceso con PID %d", pid);
        free(registro);
        free(pid_string);
        return -1;
    }

    pthread_mutex_lock(&m_paginasDisponibles);
    paginasDisponibles -= registro->numero_paginas; // Actualizo las páginas disponibles
    pthread_mutex_unlock(&m_paginasDisponibles);

    // Abro el archivo de swap --> 2)
    FILE* archivo = fopen(config_memoria->path_swap, "rb");
    if (!archivo) { // Hubo un error al abrir el archivo
        log_error(loggerMemoria, "Error al abrir el archivo de swap");
        free(registro);
        free(pid_string);
        return -1;
    }
    // Consigo la información del registro de swap --> 3)
    fseek(archivo, registro->offset, SEEK_SET); // Me muevo al offset del registro de swap

   if (!cargar_informacion_en_memoria(archivo, registro)) { // No se pudo cargar la información en memoria --> SALIO MAL
        fclose(archivo);
        pthread_mutex_lock(&m_paginasDisponibles);
        paginasDisponibles += registro->numero_paginas; // No use estas páginas, las vuelvo a marcar como disponibles
        pthread_mutex_unlock(&m_paginasDisponibles);
        free(pid_string);
        free(registro);
        return -1;
    }
    // Actualizo las métricas del proceso --> 7) 
    pthread_mutex_lock(&m_diccionario_de_metricas);
    t_metricas* metricas = dictionary_get(diccionario_de_metricas, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_metricas);

    metricas->subidas_mem += 1; // Actualizo las métricas de subidas a memoria

    //log_debug(loggerMemoria, "Proceso con PID %d ha sido traído de vuelta a memoria", pid);
    free(pid_string); // Liberar la cadena de PID
    free(registro);
    return 1; // Salio bien
}

bool cargar_informacion_en_memoria(FILE* archivo, t_registro_swap* registro) {
    // Primero consigo el proceso del PID
    char* pid_string = string_itoa(registro->PID);  
    pthread_mutex_lock(&m_diccionario_de_procesos);
    t_proceso* proceso = dictionary_get(diccionario_de_procesos, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_procesos);

    // Creo la tabla de páginas
    tabla_paginas_crear(proceso); // Paso 4 --> Crear la tabla de páginas del proceso
    pthread_mutex_lock(&m_diccionario_de_paginas_por_proceso);
    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, pid_string);
    pthread_mutex_unlock(&m_diccionario_de_paginas_por_proceso);

    if(tabla == NULL) {
        log_error(loggerMemoria, "No existe la tabla de páginas para el proceso con PID %d", proceso->PID);
        free(pid_string); // Liberar la cadena de PID
        return false; // Error al intentar cargar la información en memoria
    }

    // Paso 5 --> Marcar como ocupadas las páginas que se leyeron --> No es necesario, al crear la tabla de páginas ya se marcan las páginas ocupadas.
    
    t_list* marcos = list_create(); // Lista para almacenar los marcos ocupados
    obtenerPaginas(marcos, tabla, pid_string); // Llenar la lista con los marcos físicos

    for (int i = 0; i < registro->numero_paginas; i++) {
        void* pagina = malloc(config_memoria->tam_pagina);
        fread(pagina, config_memoria->tam_pagina, 1, archivo);
        cargar_pagina_en_memoria(pagina, (int)(intptr_t)list_get(marcos, i), proceso->PID);
        free(pagina);  // ✅ Liberar la memoria que vos mismo alocaste
    }

    // // Leer la información del archivo y cargar en memoria de usuario
    // for (int i = 0; i < registro->numero_paginas; i++) { // Paso 6 --> Cargar en la memoria de usuario la información que se leyó del swap
    //     void* pagina = malloc(config_memoria->tam_pagina);
    //     fread(pagina, config_memoria->tam_pagina, 1, archivo);
    //     // if(fread(pagina, config_memoria->tam_pagina, 1, archivo) != 1) {
    //     //     log_error(loggerMemoria, "Error al leer la página %d del archivo de swap para el PID %d", i, proceso->PID);
    //     //     free(pagina);
    //     //     return false;
    //     // }
    //     cargar_pagina_en_memoria(pagina, (int)(intptr_t)list_get(marcos, i), proceso->PID); // Cargar la página en memoria de usuario (paso 6)
    // }

    fclose(archivo); // Cierro el archivo
    //list_destroy_and_destroy_elements(marcos, free);
    list_destroy(marcos);

    free(pid_string); // Liberar la cadena de PID

    return true; // Salio bien
}