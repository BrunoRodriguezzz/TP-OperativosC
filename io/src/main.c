#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>


int main(int argc, char* argv[]) {
    // int conexion;
	// char* ip;
	// char* puerto;

    // logger = log_create("IO.log", "IO", true, LOG_LEVEL_INFO);
    // log_info(logger, "Llego la cabra");
    
    // t_config* config = iniciar_config("io.config");
    // ip = config_get_string_value(config, "IP_KERNEL");
    // puerto = config_get_string_value(config, "PUERTO_KERNEL");

    // conexion = crearConexionCliente(ip, puerto);

    // enviar_mensaje("¡Hola desde IO!", conexion);

    // terminar_programa(conexion, logger, config);

    t_list* lista = list_create();
    int i;
    for(i = 0; i < 2; i++) {
        int* numero = malloc(sizeof(int));
        *numero = i;
        list_add(lista, numero);
    }
    for(i = 0; i < list_size(lista)+1; i++) {
        int* numero = list_get(lista, i);
        printf("Elemento %d: %d\n", i, *numero);
    }
    
    return 0;
}