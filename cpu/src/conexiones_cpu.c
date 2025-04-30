#include "conexiones_cpu.h"

void* conectar_con_kernel_dispatch(char* id_cpu) {
    int conexion_kernel;
    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_kernel = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");

    // Conexión a Kernel
    conexion_kernel = crearConexionCliente(ip_kernel, puerto_kernel);
    if (conexion_kernel == -1) {
        log_error(logger, "Fallo al conectar con Kernel");
        return -1;
    }

    // Enviar el ID del CPU al Kernel
    if(enviar_identificador_a_kernel(id_cpu, conexion_kernel)){ //buen handshake
        log_info(logger, "Handshake enviado al Kernel con ID: %s", id_cpu);
    }
    else{ // mal
        log_error(logger, "Fallo al enviar el ID del CPU al Kernel");
        exit(1);
    }

    pcb* PCB = recibirPCB(conexion_kernel);
    
    if (PCB == NULL) {
        log_error(logger, "Fallo al recibir el PCB del Kernel");
        return -1;
    }

    sem_post(&sem_esperar_pcb);

}

void conectar_con_kernel_interrupt(char* id_cpu) {
    int conexion_kernel;
    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_kernel = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Conexión a Kernel
    conexion_kernel = crearConexionCliente(ip_kernel, puerto_kernel);
    if (conexion_kernel == -1) {
        log_error(logger, "Fallo al conectar con Kernel");
        return -1;
    }

    // Enviar el ID del CPU al Kernel
    if(enviar_identificador_a_kernel(id_cpu, conexion_kernel)){ //buen handshake
        log_info(logger, "Handshake enviado al Kernel con ID: %s", id_cpu);
    }
    else{ // mal
        log_error(logger, "Fallo al enviar el ID del CPU al Kernel");
        exit(1);
    }

}

void conectar_con_memoria(pcb* pcb_resultado) {
    int conexion_memoria;
    char* ip_memoria = config_get_string_value(config_cpu, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(config_cpu, "PUERTO_MEMORIA");

    // Conexión a Memoria
    conexion_memoria = crearConexionCliente(ip_memoria, puerto_memoria);
    if (conexion_memoria == -1) {
        log_error(logger, "Fallo al conectar con Memoria");
        return -1;
    }

    sem_wait(sem_esperar_pcb);
    
    fetch(conexion_memoria, pcb_resultado); //llama a la funcion fetch que hace el fetch y el decode-execute

}

