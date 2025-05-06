#include "main.h"

int main() {
    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);

    inicializar_config("memoria.config");

    char* puerto = config_memoria->puerto_escucha;

    int fd_memoria = crearConexionServidor(puerto);
	log_info(logger, "Servidor listo para recibir al cliente");
    while (server_escuchar(fd_memoria));

    return 0;

}