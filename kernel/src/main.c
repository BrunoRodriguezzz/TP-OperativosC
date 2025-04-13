#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>

int main(int argc, char* argv[]) {

    int conexion;
	char* ip;
	char* puerto;

    t_log* logger = iniciar_logger();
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

