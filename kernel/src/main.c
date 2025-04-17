#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include "main.h"


int main(int argc, char* argv[]) {

    int conexion;
	char* ip;
	char* puerto;
    int iret1, iret2, iret3;

    ///server
    logger = log_create("kernel.log", "Kernel", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabra");
    t_config* config = iniciar_config("kernel.config");

    char* puertoDispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    char* puertoInterrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    char* puertoIO = config_get_string_value(config, "PUERTO_ESCUCHA_IO");    

    pthread_t hiloIO, hiloCPUDispatch, hiloCPUInterrupt;
    pthread_create(&hiloCPUDispatch, NULL, crearConexionServidorHilo, (void*) puertoDispatch);
    pthread_create(&hiloCPUInterrupt, NULL, crearConexionServidorHilo, (void*) puertoInterrupt);
    pthread_create(&hiloIO, NULL, crearConexionServidorHilo, (void*) puertoIO);
    
    pthread_join(hiloIO, &iret1);
	pthread_join(hiloCPUDispatch, &iret2);
    pthread_join(hiloCPUInterrupt, &iret3);

    /// cliente
    ip = config_get_string_value(config, "IP_MEMORIA");
    puerto = config_get_string_value(config, "PUERTO_MEMORIA");

    conexion = crearConexionCliente(ip, puerto);

    enviar_mensaje("¡Hola desde Kernel!", conexion);

    terminar_programa(conexion, logger, config);
    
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