#include "conexiones_cpu.h"

/*int conectar_con_kernel(char* id_cpu, pcb* PCB) {
    int conexion_dispatch;
    int conexion_interrupt;

    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_dispatch = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");
    char* puerto_interrupt = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Conexión a Dispatch
    conexion_dispatch = crearConexionCliente(ip_kernel, puerto_dispatch);
    if (conexion_dispatch == -1) {
        log_error(logger, "Fallo al conectar con Kernel (Dispatch)");
    }
    // Conexión a Interrupt
    conexion_interrupt = crearConexionCliente(ip_kernel, puerto_interrupt);
    if (conexion_interrupt == -1) {
        log_error(logger, "Fallo al conectar con Kernel (Interrupt)");
    }
    
    
    //mando el id del cpu mediante un paquete al kernel
    pthread_t hilo1;
    id_kernel* id_socketKernel1 = malloc(sizeof(id_kernel));
    id_socketKernel1->id_cpu = id_cpu;
    id_socketKernel1->socket_cliente = conexion_dispatch;

    pthread_create(&hilo1, NULL, (void*) enviar_identificador_a_kernel, (void*) id_socketKernel1);
    pthread_detach(hilo1);

    pthread_t hilo2;
    id_kernel* id_socketKernel2 = malloc(sizeof(id_kernel));
    id_socketKernel2->id_cpu = id_cpu;
    id_socketKernel2->socket_cliente = conexion_interrupt;
    
    pthread_create(&hilo2, NULL, (void*) enviar_identificador_a_kernel, (void*) id_socketKernel2);
    pthread_detach(hilo2);

    int result1;
    int result2;

    recv(conexion_dispatch, &result1, sizeof(int), MSG_WAITALL);
    recv(conexion_interrupt, &result2, sizeof(int), MSG_WAITALL);

    
    if (result1 == 1 && result2 == 1) {
        return 1;
    } else {
        return 0;
    }
    
}*/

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

    // pido a kernel que me envie el pcb
    // preguntar a bruno como hago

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
    
    enviarPCB_a_memoria(pcb_resultado, conexion_memoria); //a hacer
}

