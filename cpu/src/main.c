
//#define HANDSHAKE 1

#include "main.h"

int main(int argc, char* argv[]) {
    char log_file_name[32];
    sprintf(log_file_name, "cpu_%s.log", argv[1]);
    logger = log_create(log_file_name, "CPU", true, LOG_LEVEL_INFO);
    
    levantar_configuracion("cpu.config");
    sem_init(&sem_esperar_pcb, 0, 0); // no se bien donde ponerlo, aca funciona pero tal vez no es el mejor lugar. Tal vez lo mejor seria tener una funcion que inicialice las variables globales, y ahi meto eso.
    
    pthread_t hilo_mem;
    pthread_create(&hilo_mem, NULL, (void*) conectar_con_memoria, NULL);
    
    pthread_t hilo_dispatch;
    pthread_create(&hilo_dispatch, NULL, (void*) conectar_con_kernel_dispatch, (void*) argv[1]);

    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, (void*) conectar_con_kernel_interrupt, (void*) argv[1]);

    pthread_join(hilo_dispatch, NULL);
    pthread_join(hilo_interrupt, NULL);
    pthread_join(hilo_mem, NULL);    

    limpiar_recursos();

    return 0;
}

void limpiar_recursos() {
    log_destroy(logger);
    config_destroy(config_cpu);
    if (tlb != NULL)free(tlb);
    destruir_cache();
}
