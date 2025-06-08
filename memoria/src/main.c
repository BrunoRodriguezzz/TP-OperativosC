#include "main.h"

int main() {
    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    inicializar_config("memoria.config");
    int fd_memoria = crearConexionServidor(config_memoria->puerto_escucha);
	log_info(logger, "Servidor listo para recibir al cliente");
    //crear diccionario tabla de pag general

    while (server_escuchar(fd_memoria));
    return 0;
}