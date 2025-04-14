#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include "main.h"

void terminar_programa(int conexion, t_log* logger, t_config* config)
{
	/* Y por ultimo, hay que liberar lo que utilizamos (conexion, log y config) 
	  con las funciones de las commons y del TP mencionadas en el enunciado */
	  log_destroy (logger);
	  config_destroy (config);
      liberar_conexion(conexion);
}

int main(int argc, char* argv[]) {

    int conexion;
	char* ip;
	char* puerto;

    // iniciar_logger();
    logger = log_create("memoria_log.log", "Memoria", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabra");
    
    t_config* config = iniciar_config("kernel.config");
    ip = config_get_string_value(config, "IP_MEMORIA");
    puerto = config_get_string_value(config, "PUERTO_MEMORIA");

    conexion = crearConexionCliente(ip, puerto);

    enviar_mensaje("¡Hola desde Kernel!", conexion);

    terminar_programa(conexion, logger, config);
    
    return 0;
}