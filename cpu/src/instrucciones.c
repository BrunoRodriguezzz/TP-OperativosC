#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>

//funcion que recibe PID Y PC   

void leer_archivo(int socket_kernel){
    int pid;
    int pc;
    int desplazamiento = 0;
    int size;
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

}


void leer_archivoPseudo(int socket_kernel) {
    int size;
    int tam = 0;
    int pid;
    int desplazamiento = 0;
    void *buffer = recibir_buffer(&size, socket_kernel);

    // Recibimos el PID:
    memcpy(&pid, buffer + desplazamiento, sizeof(int));
    desplazamiento += sizeof(int);

    // Recibimos el tamaño del archivo:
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

    //Abrimos archivo_path para leer broOOOOoooOoder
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
    ssize_t read;        
    t_list *lista_de_instrucciones = list_create();
    t_list *parametros_instruccion;

    // leemos el archivo y lo pasamos a una lista
    while ((read = getline(&cadena, &len, archivo)) != -1) { // && program_counter != -1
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

    //liberar_lista_instrucciones(lista_de_instrucciones);
}
