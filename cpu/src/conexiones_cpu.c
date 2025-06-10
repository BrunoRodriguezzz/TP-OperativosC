#include "conexiones_cpu.h"

void conectar_con_kernel_dispatch(void* id_cpu_) {
    char* id_cpu = (char*) id_cpu_;
    int conexion_kernel;
    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_kernel = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");

    // Conexión a Kernel
    conexion_kernel = crearConexionCliente(ip_kernel, puerto_kernel);
    if (conexion_kernel == -1) {
        log_error(logger, "Fallo al conectar con Kernel");
        exit(1);
    }

    // Enviar el ID del CPU al Kernel
    if(enviar_identificador_a_kernel(id_cpu, conexion_kernel)){ //buen handshake
        log_info(logger, "Handshake enviado al Kernel con ID: %s", id_cpu);
    }
    else{ // mal
        log_error(logger, "Fallo al enviar el ID del CPU al Kernel");
        exit(1);
    }

    op_code codigo_operacion = recibir_operacion(conexion_kernel);

    log_info(logger, "Esperando PCB del Kernel");
    
    PCB_CPU = recibirPCB(conexion_kernel);  // el PCB es global
    
    if (PCB_CPU == NULL) {
        log_error(logger, "Fallo al recibir el PCB del Kernel");
        exit(1);
    }

    log_info(logger, "PCB recibido del Kernel");

    ciclo_instruccion();
    
    sem_post(&sem_esperar_pcb);
    
    liberar_conexion(conexion_kernel);
}

void conectar_con_kernel_interrupt(void* id_cpu_) {
    char* id_cpu = (char*) id_cpu_;
    int conexion_kernel;
    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_kernel = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Conexión a Kernel
    conexion_kernel = crearConexionCliente(ip_kernel, puerto_kernel);
    if (conexion_kernel == -1) {
        log_error(logger, "Fallo al conectar con Kernel");
        exit(1);
    }

    // Enviar el ID del CPU al Kernel
    if(enviar_identificador_a_kernel(id_cpu, conexion_kernel)){ //buen handshake
        log_info(logger, "Handshake enviado al Kernel (Interrupt) con ID: %s", id_cpu);
    }
    else{ // mal
        log_error(logger, "Fallo al enviar el ID del CPU al Kernel");
        exit(1);
    }

    while(1){
        int mensaje;
        int bytes = recv(conexion_kernel_interrupt, &mensaje, sizeof(int), MSG_DONTWAIT);

        if(bytes > 0){
            log_info(logger, "## Llega interrupcion al puerto Interrupt");
            atomic_store(&interrupt_flag, 1);
        }

        usleep(1000); 
    }
    
    return NULL;
}

void conectar_con_memoria() {
    int conexion_memoria;
    char* ip_memoria = config_get_string_value(config_cpu, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(config_cpu, "PUERTO_MEMORIA");


    // Conexión a Memoria
    conexion_memoria = crearConexionCliente(ip_memoria, puerto_memoria);
    if (conexion_memoria == -1) {
        log_error(logger, "Fallo al conectar con Memoria");
        exit(1);
    }

    log_info(logger, "conectado a memoria");

    sem_wait(&sem_esperar_pcb);

    log_info (logger, "entre al semaforo");
    enviarPCB_a_memoria(PCB_CPU, conexion_memoria);
    
    ciclo_instruccion(conexion_memoria);

    liberar_conexion(conexion_memoria);

}

