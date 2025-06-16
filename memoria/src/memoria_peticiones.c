#include "memoria_peticiones.h"

int server_escuchar(int server_socket) {
    int cliente_socket = esperarCliente(server_socket); // Se conecta alguien
    int* socket_cliente = malloc(sizeof(int));
    *socket_cliente = cliente_socket;

    if (cliente_socket != -1) {

        pthread_t hilo;
        pthread_create(&hilo, NULL, procesar_conexion, (void*) socket_cliente);
        pthread_detach(hilo);
        return 1;
    }
    
    return 0;
}

void* procesar_conexion(void* arg) {
    int cliente_fd = *(int*) arg;
    free(arg); // libera el malloc del main
	while (1) {
        int cod_op = recibir_operacion(cliente_fd);

        switch (cod_op) {
            case SOLMEMORIAKERNEL: //DESDE KERNEL
                usleep(config_memoria->retardo_memoria); // Siempre antes de responder 
                log_info(loggerMemoria, "Kernel Conectado - FD del socket: %d", cliente_fd);
                log_debug(loggerMemoria, "Recibí un pedido de memoria de kernel");
                int rta = procesar_solicitud_memoria(cliente_fd);
                enviar_respuesta_a_kernel(cliente_fd, rta);
                break;
            case INIT_PROC: //DESDE KERNEL
                usleep(config_memoria->retardo_memoria); // Siempre antes de responder
                log_info(loggerMemoria, "Kernel Conectado - FD del socket: %d", cliente_fd);
                log_debug(loggerMemoria, "Iniciando proceso");
                iniciar_proceso(cliente_fd); 
                log_debug(loggerMemoria, "Proceso iniciado correctamente");   
                break;
            case DUMP_MEMORY: //DESDE KERNEL
                usleep(config_memoria->retardo_swap); // En este caso como hacemos el dump, usamos el retardo de swap
                // Recibo unicamente el PID.
                t_list* lista = recibir_paquete(cliente_fd); // Obtengo el contenido del paquete
                int pid = *(int*) list_get(lista, 0); // Obtengo el PID del paquete
                log_info(loggerMemoria, "## PID: %d - Memory Dump solicitado", pid); // LOG OBLIGATORIO
                list_destroy(lista); // Destruyo la lista de paquete
                int rtaDump = memory_dump(pid); // Realizo el dump de memoria
                send(cliente_fd, &rtaDump, sizeof(int), 0); // Envio la respuesta al kernel --> 1 si se pudo, -1 si no se pudo
                break;
            case PEDIDO_INSTRUCCION: //DESDE CPU
                usleep(config_memoria->retardo_memoria); // Siempre antes de responder
                log_debug(loggerMemoria, "CPU me pidio una intruccion");
                pcb* PCB = recibirPCB(cliente_fd);
                log_debug(loggerMemoria, "recibi pcb, PID: %d PC: %d", PCB->PID, PCB->PC);
                enviar_instruccion_a_cpu(cliente_fd, PCB);
                break;
            case OP_WRITE_MEMORIA: //DESDE CPU
                usleep(config_memoria->retardo_memoria); 
                log_debug(loggerMemoria, "CPU me hizo un pedido de escritura de memoria");
                manejar_write_memoria(cliente_fd);
                break;
            case OP_READ_MEMORIA: //DESDE CPU
                usleep(config_memoria->retardo_memoria); 
                log_debug(loggerMemoria, "CPU me hizo un pedido de lectura de memoria");
                manejar_read_memoria(cliente_fd);
            default: // Se desconcto --> Return
                return NULL;
            }
        }
	return 0;

}


int procesar_solicitud_memoria(int cliente_fd){

    t_list* lista = recibir_paquete(cliente_fd);
    //int tamanio = *(int*) list_get(lista, 0);    OTRA FORMA DE HACERLO
    int tamanio; 
    memcpy(&tamanio, list_get(lista, 0), sizeof(int));
    list_destroy(lista);

    if(paginasDisponibles >= calcular_numero_paginas(tamanio)){
        log_debug(loggerMemoria, "Hay suficiente memoria disponible");
        return 1;
    }
    else{
        log_warning(loggerMemoria, "No hay suficiente memoria disponible");
        return 0;
    }

}

void enviar_respuesta_a_kernel(int cliente_fd, int rta){
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = RTAMEMORIAKERNEL;
    agregar_a_paquete(paquete, &rta, sizeof(int));
    enviar_paquete(paquete, cliente_fd);
    eliminar_paquete(paquete);
}

void manejar_write_memoria(int socket_cliente) {
    t_list* parametros = recibir_paquete(socket_cliente);
    int pid = *(int*) list_get(parametros, 0);
    int direccion_fisica = *(int*) list_get(parametros, 1);
    int tamanio = *(int*) list_get(parametros, 2);
    char* datos = list_get(parametros, 3);

    memcpy(memoriaUsuario + direccion_fisica, datos, tamanio);

    log_info(loggerMemoria, "## PID: %d - Escritura - Dir. Física: %d - Valor: %s", pid, direccion_fisica, datos);

    int ok = OP_RTA_WRITE;  // o definí OP_OK si querés
    send(socket_cliente, &ok, sizeof(int), 0);

    list_destroy_and_destroy_elements(parametros, free);
}

void manejar_read_memoria(int socket_cliente) {
    t_list* parametros = recibir_paquete(socket_cliente);
    int pid = *(int*) list_get(parametros, 0);
    int direccion_fisica = *(int*) list_get(parametros, 1);
    int tamanio = *(int*) list_get(parametros, 2);

    char* datos = malloc(tamanio);
    memcpy(datos, memoriaUsuario + direccion_fisica, tamanio);

    log_info(loggerMemoria, "## PID: %d - Lectura - Dir. Física: %d - Valor: %s", pid, direccion_fisica, datos);

    int codigo = OP_RTA_READ;
    send(socket_cliente, &codigo, sizeof(int), 0);

    send(socket_cliente, &tamanio, sizeof(int), 0);
    send(socket_cliente, datos, tamanio, 0);

    free(datos);
    list_destroy_and_destroy_elements(parametros, free);
}
