#include <main.h>

int main(int argc, char* argv[]) { // argc son la cantidad de argumentos y argv son los argumentos, argv[0] es el nombre del programa y argv[1] es el primer argumento
    if (argc != 2) {
        printf("El uso correcto es: %s <identificador>\n", argv[0]);
        return 1;
    }
    iniciar_config_io();
    logger = log_create("IO.log", "IO", true, LOG_LEVEL_INFO);
    
    log_info(logger, "Iniciando IO con ID: %s", argv[1]);

    iniciar_conexiones_io(argv[1]);
    
    return 0;
}