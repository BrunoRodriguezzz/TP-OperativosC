#include "main.h"

int main() {
    iniciarMemoria();
    log_info(loggerMemoria, "Memoria iniciada correctamente: ");
    int fd_memoria = crearConexionServidor(config_memoria->puerto_escucha);

    while (server_escuchar(fd_memoria));
    return 0;
}