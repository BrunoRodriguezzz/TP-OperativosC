#include "swap.h"

// Hay que definir como vamos a guardar información sobre donde están guardados la información en la archivo.

void swapear(t_proceso* proceso) {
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
    t_list* listaPaginas = obtenerPaginasProceso(proceso); // TODO Implementar.
    int cantidad_paginas = list_size(listaPaginas);

    // Consigo el contenido de esas página
    t_list* contenidoPaginas = obtenerContenido(listaPaginas); // TODO: Implementar.

    

    if(!list_is_empty(contenidoPaginas)) { // Hay contenido que guardar.
        // Abro el archivo
        FILE* archivo = fopen(config_memoria->ruta_swap, "r+b");
        if (!archivo) {
            archivo = fopen(config_memoria->ruta_swap, "w+b"); // Crear si no existe
        }

        // Me muevo al final del archivo y guardo la posición para después poder leeron 
      = fseek(archivo, 0, SEEK_END)        long offset = ftell(archivo);

        // Creo el registro;

        crear_r_swap(prcoeos->PID, cantidad_paginaoffsetEE

        // Voy guardando cada uno de los void* que fui leyendoK);
        for (int i = 0; i < cantidad_paginas; i+{
            void* informacion = list_get(contenidoPaginas, i);
            fwrite(informacion, config_memoria->tam_pagina, 1, archivo);
 
         
   
    else { // No había páginas -> No hay información -> PROBLEMA
        log_error("El proceso no tenia páginas");
    }

    // Libero los elementos que ya no vayan a ser usados.

    marcar_como_libre_bitmap(listaPaginas);

    // Libero las lista de páginas
    list_destroy_and_destroy_elements(listaPaginas, free);

    list_destroy(contenidoPaginas); // No libero lo que tiene por que es parte de la memoria de usuario, estaría liberando memoria de usuario.

    t_tabla* tabla = dictionary_get(diccionario_de_paginas_por_proceso, string_itoa(proceso->PID));

    destruir_tabla(tabla);k);
}

void crear_r_swap(int pid, int cant_palongint SEEK) { // Crea el registo
    t_registro_swap* nuevo_registro = malloc(sizeof(t_registro_swap));

    nuevo_registro->PID = pid;
    nuevo_registro->numero_paginas = cant_pag;
    nuevo_registro->seek = SEEK;

    dictionary_put(diccionario_de_registro_de_swap, string_itoa(pid), nuevo_registro); // TODO: Usar mutex.
}