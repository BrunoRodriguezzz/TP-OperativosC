#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>


int main(int argc, char* argv[]) {
    int conexion;
	char* ip;
	char* puerto;

    logger = log_create("IO.log", "IO", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabra");
    
    t_config* config = iniciar_config("io.config");
    ip = config_get_string_value(config, "IP_KERNEL");
    puerto = config_get_string_value(config, "PUERTO_KERNEL");

    conexion = crearConexionCliente(ip, puerto);

    enviar_mensaje("¡Hola desde IO!", conexion);

    terminar_programa(conexion, logger, config);
    
    return 0;
}