#include "conexiones_cpu.h"

void conectar_con_kernel_dispatch(void* id_cpu_) {
    char* id_cpu = (char*) id_cpu_;
    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_kernel = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");

    // Conexión a Kernel
    conexion_kernel_dispatch = crearConexionCliente(ip_kernel, puerto_kernel);
    if (conexion_kernel_dispatch == -1) {
        log_error(logger, "Fallo al conectar con Kernel");
        exit(1);
    }

    // Enviar el ID del CPU al Kernel
    if(enviar_identificador_a_kernel(id_cpu, conexion_kernel_dispatch)){ //buen handshake
        log_info(logger, "Handshake enviado al Kernel con ID: %s", id_cpu);
    }
    else{ // mal
        log_error(logger, "Fallo al enviar el ID del CPU al Kernel");
        exit(1);
    }
    
    while(1) { // si cpu es la encargada de terminar la conexion, entonces hay que poner una condicion para que salga. Se me ocurre usar algo tipo: atomic_store(&cpu_terminada, true);
        op_code codigo_operacion = recibir_operacion(conexion_kernel_dispatch);
        log_info(logger, "Esperando PCB del Kernel");
        
        pthread_mutex_lock(&mutex_pcb);
        PCB_CPU = recibirPCB(conexion_kernel_dispatch); // el PCB es global
        pthread_mutex_unlock(&mutex_pcb);
        
        if (PCB_CPU == NULL) {
            log_error(logger, "Fallo al recibir el PCB del Kernel");
            exit(1);
        }
    
        log_info(logger, "PCB recibido del Kernel");
        sem_post(&sem_esperar_pcb);
    }
    
    //liberar_conexion(conexion_kernel_dispatch);
    // estoy 90% seguro que kernel va a liberar la conexion
}

void conectar_con_kernel_interrupt(void* id_cpu_) {
    char* id_cpu = (char*) id_cpu_;
    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_kernel = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Conexión a Kernel
    conexion_kernel_interrupt = crearConexionCliente(ip_kernel, puerto_kernel);
    if (conexion_kernel_interrupt == -1) {
        log_error(logger, "Fallo al conectar con Kernel");
        exit(1);
    }

    // Enviar el ID del CPU al Kernel
    if(enviar_identificador_a_kernel(id_cpu, conexion_kernel_interrupt)){ //buen handshake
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
}

void conectar_con_memoria() {
    char* ip_memoria = config_get_string_value(config_cpu, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(config_cpu, "PUERTO_MEMORIA");

    // Conexión a Memoria
    conexion_memoria = crearConexionCliente(ip_memoria, puerto_memoria);
    log_info(logger, "Conexion actual: %d", conexion_memoria);
    if (conexion_memoria == -1) {
        log_error(logger, "Fallo al conectar con Memoria");
        exit(1);
    }

    log_info(logger, "conectado a memoria");

    obtener_entradas_a_tabla();

    log_debug(logger, "Tenemo entrada chavales: %d", CANT_ENTRADAS_TABLA);
    log_info(logger, "Conexion actual: %d", conexion_memoria);

    while (1) {
        sem_wait(&sem_esperar_pcb);
        ciclo_instruccion();
    }

}

void obtener_entradas_a_tabla() {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_CANT_ENTRADAS_A_TABLA;

    int envio = 1;

    agregar_a_paquete(paquete, &envio, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    log_debug(logger, "Esperando respuesta de Memoria para obtener entradas a tabla");

    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    if (codigo_operacion != PEDIDO_CANT_ENTRADAS_A_TABLA) {
        log_error(logger, "Error al recibir la respuesta de Memoria para obtener entradas a tabla");
        exit(1);
    }

    t_list* lista = recibir_paquete(conexion_memoria);
    if (list_size(lista) < 2) {
        log_error(logger, "Error al recibir la lista de entradas a tabla desde Memoria");
        list_destroy(lista);
        exit(1);
    }
    
    memcpy(&CANT_ENTRADAS_TABLA, list_get(lista, 0), sizeof(int)); // es global CANT_ENTRADAS_TABLA
    memcpy(&TAM_PAGINA, list_get(lista, 1), sizeof(int)); // es global TAM_PAGINA

    list_destroy_and_destroy_elements(lista, free);
}
