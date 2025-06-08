#include "main.h"

int main() {
    iniciarMemoria();

    int fd_memoria = crearConexionServidor(config_memoria->puerto_escucha);
    log_debug(loggerMemoria, "Servidor listo para recibir al cliente");

    while (server_escuchar(fd_memoria));
    return 0;
}