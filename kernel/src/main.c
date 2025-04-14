#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include "main.h"


void iniciar_logger(void) {
    logger = log_create("memoria_log.log", "Memoria", true, LOG_LEVEL_INFO);

    if (logger == NULL) {
        printf("No se pudo crear el logger\n");
        abort();
    }
}

void terminar_programa(int conexion, t_log* logger, t_config* config)
{
	/* Y por ultimo, hay que liberar lo que utilizamos (conexion, log y config) 
	  con las funciones de las commons y del TP mencionadas en el enunciado */
	  log_destroy (logger);
	  config_destroy (config);
	 // liberar_conexion (conexion);
}


int main(int argc, char* argv[]) {

    int conexion;
	char* ip;
	char* puerto;

    iniciar_logger();
    log_info(logger, "Llego la cabra");
    
    t_config* config = iniciar_config();
    ip = config_get_string_value(config, "IP");
    puerto = config_get_string_value(config, "PUERTO");

    conexion = crearConexionCliente(ip, puerto);

    enviar_mensaje("¡Hola desde Kernel!", conexion);

    terminar_programa(conexion, logger, config);
    
    return 0;
}

t_config* iniciar_config(void)
{
	t_config* nuevo_config = config_create("kernel.config");

    if (nuevo_config == NULL) {
        printf("No se pudo leer el archivo de configuración\n");
        abort();
    }

    return nuevo_config;
}



