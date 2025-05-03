#include "main.h"

int main() {
	char* puertoMEM;
    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    
	t_config* configMEM = iniciar_config("memoria.config");
	puertoMEM = config_get_string_value(configMEM, "PUERTO_ESCUCHA");

    int fd_memoria = crearConexionServidor(puertoMEM);
	//log_info(logger, "Servidor listo para recibir al cliente");
    while (server_escuchar(fd_memoria));

    return 0;

}
