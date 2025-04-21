
#include "main.h"

int main(int argc, char* argv[]) {
    // Inicializar el logger
    logger = log_create("kernel.log", "Kernel", 1, LOG_LEVEL_INFO);
    // Inicializar la configuración
    iniciar_config_kernel();
    // Inicializar las conexiones
    iniciarConexionesKernel(); // A partir de aca deberia poder recibir todas las conexiones

    // Conectarme a memoria
    if (solicitarEspacioMemoria(10)) {
        log_info(logger, "Se pudo solicitar espacio de memoria");
    }
    else {
        log_error(logger, "No se pudo solicitar espacio de memoria");
    }
    pause();
    return 0;
}

// pthread_t hiloKernel, hiloCPU;

// 	int* fd_kernel = malloc(sizeof(int));
//     *fd_kernel = server_fd;
//     pthread_create(&hiloKernel, NULL, funcionPrueba, (void*) fd_kernel);


// 	int* fd_cpu = malloc(sizeof(int));
//     *fd_cpu = server_fd;
//     pthread_create(&hiloCPU, NULL, funcionPrueba, (void*) fd_cpu);

//     pthread_join(hiloKernel, NULL);
//     pthread_join(hiloCPU, NULL);

//     return 0;
// },