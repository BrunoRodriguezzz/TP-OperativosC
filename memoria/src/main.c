#include "main.h"

int main() {
    iniciarMemoria();

    int fd_memoria = crearConexionServidor(config_memoria->puerto_escucha);

    while (server_escuchar(fd_memoria));
    return 0;
}