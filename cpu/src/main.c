
//#define HANDSHAKE 1

#include "main.h"

int main(int argc, char* argv[]) {

    logger = log_create("cpu.log", "CPU", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabrita!! :3 >:(");
    
    levantar_configuracion("cpu.config");
    
    pthread_t hilo_mem;
    pthread_create(&hilo_mem, NULL, (void*) conectar_con_memoria, NULL);
    
    pthread_t hilo_dispatch;
    pthread_create(&hilo_dispatch, NULL, (void*) conectar_con_kernel_dispatch, (void*) argv[1]); //

    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, (void*) conectar_con_kernel_interrupt, (void*) argv[1]);

    pthread_join(hilo_dispatch, NULL);
    pthread_join(hilo_interrupt, NULL);
    pthread_join(hilo_mem, NULL);    

    
    return 0;
}
