#include <cpu/src/main.h>
#
sem_t sem_esperar_pcb;

void inicializar_semaforo() {
    sem_init(&sem_esperar_pcb, 0, 0);
}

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
    
    levantar_configuracion("cpu.config");

    pthread_t hilo_dispatch;
    pthread_create(&hilo_dispatch, NULL, (void*) conectar_con_kernel_dispatch, (void*) args);
    //pthread_detach(hilo_dispatch);

    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, conectar_con_kernel_interrupt, (void*) args);
    //pthread_join(hilo_interrupt), (void**)&pcb_resultado);

    pthread_t hilo_mem;
    pthread_create(&hilo_mem, NULL, (void*) conectar_con_memoria, (void*) pcb_resultado);
    //pthread_detach(hilo_mem);

    enviar_mensaje("¡Hola desde CPU!", conexionMemoria);
    enviar_mensaje("¡Hola desde CPU! >:(", conexionKernelDispatch);
    enviar_mensaje("¡Hola desde CPU! :v", conexionKernelInterrupt);
    liberar_conexion(conexionKernelDispatch);
    liberar_conexion(conexionKernelInterrupt);
    terminar_programa(conexionMemoria, logger, config);
    
    return 0;
}

