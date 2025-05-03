
#define HANDSHAKE 1

#include "main.h"

void inicializar_semaforo() {
    sem_init(&sem_esperar_pcb, 0, 0);
}

int main(int argc, char* argv[]) {

    logger = log_create("CPU.log", "CPU", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabrita!! :3 >:(");
    
    levantar_configuracion("cpu.config");

    pthread_t hilo_dispatch;
    pthread_create(&hilo_dispatch, NULL, (void*) conectar_con_kernel_dispatch, (void*) argv[0]);
    //pthread_detach(hilo_dispatch);

    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, conectar_con_kernel_interrupt, (void*) argv[0]);
    //pthread_join(hilo_interrupt), (void**)&pcb_resultado);

    pthread_t hilo_mem;
    pthread_create(&hilo_mem, NULL, (void*) conectar_con_memoria, NULL);
    //pthread_detach(hilo_mem);

    terminar_programa(conexionMemoria, logger, config);
    
    return 0;
}
