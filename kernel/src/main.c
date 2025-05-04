
#include "main.h"

int main(int argc, char* argv[]) {
    // Inicializar el logger
    logger = log_create("kernel.log", "Kernel", 1, LOG_LEVEL_INFO);
    inicializarDiccionarioEstados();
    // Inicializar la configuración
    iniciar_config_kernel();
    // Inicializar las conexiones
    iniciarConexionesKernel(); // A partir de aca deberia poder recibir todas las conexiones

    // Conectarme a memoria
    // if (solicitarEspacioMemoria(10)) {
    //     log_info(logger, "Se pudo solicitar espacio de memoria");
    // }
    // else {
    //     log_error(logger, "No se pudo solicitar espacio de memoria");
    // }
    pause();
    return 0;
}    
