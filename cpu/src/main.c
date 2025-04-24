#include <cpu/src/main.h>

int main(char* args) {

    int conexionMemoria;
    int conexionKernelDispatch;
    int conexionKernelInterrupt;
	char* ipMemoria;
	char* puertoMemoria;
    char* ipKernel;
    char* puertoDispatch;
    char* puertoInterrupt;

    logger = log_create("CPU.log", "CPU", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabrita!! :3 >:(");
    
    t_config* config = iniciar_config("cpu.config");
    ipMemoria = config_get_string_value(config, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(config, "PUERTO_MEMORIA");
    ipKernel = config_get_string_value(config, "IP_KERNEL");
    puertoDispatch = config_get_string_value(config, "PUERTO_KERNEL_DISPATCH");
    puertoInterrupt = config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT");

    pthread_t hilo1;
    pthread_create(&hilo1, NULL, (void*) conectar_con_kernel_dispatch, (void*) args);
    pthread_detach(hilo1);

    pthread_t hilo2;
    pthread_create(&hilo2, NULL, conectar_con_kernel_interrupt, (void*) args);
    pthread_join(hilo2, (void**)&pcb_resultado);

    pthread_t hilo3;
    pthread_create(&hilo3, NULL, (void*) conectar_con_memoria, (void*) pcb_resultado);
    pthread_detach(hilo3);

    enviar_mensaje("¡Hola desde CPU!", conexionMemoria);
    enviar_mensaje("¡Hola desde CPU! >:(", conexionKernelDispatch);
    enviar_mensaje("¡Hola desde CPU! :v", conexionKernelInterrupt);
    liberar_conexion(conexionKernelDispatch);
    liberar_conexion(conexionKernelInterrupt);
    terminar_programa(conexionMemoria, logger, config);
    
    return 0;
}