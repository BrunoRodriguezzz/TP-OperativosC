#include "memoria_peticiones.h"

int server_escuchar(int server_socket) {
    int cliente_socket = esperarCliente(server_socket); // Se conecta alguien
    log_info(loggerMemoria, "Cliente conectado - socket: %d", cliente_socket);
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
        log_debug(loggerMemoria, "Recibí una operación de código: %d", cod_op);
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
                iniciar_proceso(cliente_fd); 
                log_debug(loggerMemoria, "Proceso iniciado correctamente");   
                break;
            case SWAP_IN: //DESDE KERNEL
                usleep(config_memoria->retardo_swap); // En este caso como hacemos el dump, usamos el retardo de swap
                // Recibo unicamente el PID.
                t_list* lista = recibir_paquete(cliente_fd); // Obtengo el contenido del paquete
                int pid = *(int*) list_get(lista, 0); // Obtengo el PID del paquete
                list_destroy_and_destroy_elements(lista, free); // Destruyo la lista de paquete y libero el PID
                int rtaSWAP = realizar_swap(pid); // Realizo el swap de memoria
                send(cliente_fd, &rtaSWAP, sizeof(int), 0); // Envio la respuesta al kernel --> 1 si se pudo, -1 si no se pudo
                break;
            case SWAP_OUT: //DESDE KERNEL
                usleep(config_memoria->retardo_swap); // Siempre antes de responder
                log_debug(loggerMemoria, "Kernel me pidio un swap out");
                t_list* listaSwap = recibir_paquete(cliente_fd); // Obtengo el contenido del paquete
                int pidSwapOut = *(int*) list_get(listaSwap, 0); // Obtengo el PID del paquete
                int rtaSwap = swap_out(pidSwapOut); // Realizo el swap out
                send(cliente_fd, &rtaSwap, sizeof(int), 0); // Envio la respuesta al kernel --> 1 si se pudo, -1 si no se pudo
                list_destroy_and_destroy_elements(listaSwap, free); // Destruyo la lista de paquete
                break;
            case DUMP_MEMORY: //DESDE KERNEL
                usleep(config_memoria->retardo_memoria); // Siempre antes de responder
                t_list* listaDump = recibir_paquete(cliente_fd); // Obtengo el contenido del paquete
                int pidDump = *(int*) list_get(listaDump, 0); // Obtengo el PID del paquete
                log_info(loggerMemoria, "## PID: %d - Memory Dump solicitado", pidDump); // LOG OBLIGATORIO
                list_destroy(listaDump); // Destruyo la lista de paquete
                int rtaDump = realizar_dump(pidDump); // Realizo el dump de memoria
                send(cliente_fd, &rtaDump, sizeof(int), 0); // Envio la respuesta al kernel --> 1 si se pudo, -1 si no se pudo
                break;
            case FINPROCESO: //DESDE KERNEL
                usleep(config_memoria->retardo_memoria); // Siempre antes de responder
                log_debug(loggerMemoria, "Kernel me pidio finalizar un proceso");
                t_list* listaFinProceso = recibir_paquete(cliente_fd); // Obtengo el contenido del paquete
                int pidFinProceso = *(int*) list_get(listaFinProceso, 0); // Obtengo el PID del paquete
                int rtaFin = terminar_proceso(pidFinProceso); // Finalizo el proceso
                list_destroy_and_destroy_elements(listaFinProceso, free); // Destruyo la lista de paquete
                send(cliente_fd, &rtaFin, sizeof(int), 0); // Envio la respuesta al kernel --> 1 si se pudo, -1 si no se pudo
                break;
            case PEDIDO_INSTRUCCION: //DESDE CPU
                usleep(config_memoria->retardo_memoria); // Siempre antes de responder
                pcb* PCB = recibirPCB(cliente_fd);
                enviar_instruccion_a_cpu(cliente_fd, PCB);
                break;
            case OP_WRITE_MEMORIA: //DESDE CPU
                usleep(config_memoria->retardo_memoria); 
                manejar_write_memoria(cliente_fd);
                break;
            case OP_READ_MEMORIA: //DESDE CPU
                usleep(config_memoria->retardo_memoria);
                manejar_read_memoria(cliente_fd);
                break;
            case PEDIDOS_DE_CPU: //DESDE CPU
                usleep(config_memoria->retardo_memoria); 
                t_list* informacion = recibir_paquete(cliente_fd);
                if((*(int*) list_get(informacion, 0)) != 1){
                    log_error(loggerMemoria, "Error al pedir los datos de la config a memoria");
                }
                list_destroy_and_destroy_elements(informacion, free);
                enviarDatosCPU(cliente_fd);
                break;
            case OP_PEDIR_FRAME_FINAL: // DESDE CPU
                usleep(config_memoria->retardo_memoria*config_memoria->cant_niveles); // Retardo por cada nivel de tabla
                t_list* infoFrame = recibir_paquete(cliente_fd);
                if (infoFrame == NULL || list_size(infoFrame) < 1) {
                    log_error(loggerMemoria, "Error al recibir infoFrame: NULL o lista vacía");
                    break;
                }
                int frame = procesarPedidoFrame(infoFrame);
                log_debug(loggerMemoria, "frame: %d", frame);
                t_paquete* paquete = crear_paquete();
                paquete->codigo_operacion = OP_RESPUESTA_FRAME;
                agregar_a_paquete(paquete, &frame, sizeof(int));
                enviar_paquete(paquete, cliente_fd);
                eliminar_paquete(paquete);
                list_destroy_and_destroy_elements(infoFrame, free);
                break;
            // case PEDIDO_CANT_ENTRADAS_A_TABLA: //DESDE CPU
            //     usleep(config_memoria->retardo_memoria); 
            //     t_list* informacion = recibir_paquete(cliente_fd);
            //     list_destroy_and_destroy_elements(informacion, free);
            //     enviarEntradasCPU(cliente_fd);
            //     break;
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

    pthread_mutex_lock(&m_paginasDisponibles);
    log_debug(loggerMemoria, "Páginas disponibles: %d y me solicitaron: %d", paginasDisponibles, calcular_numero_paginas(tamanio));
    if(paginasDisponibles >= calcular_numero_paginas(tamanio)){
        pthread_mutex_unlock(&m_paginasDisponibles);
        log_debug(loggerMemoria, "Hay suficiente memoria disponible");
        return 1;
    }
    else{
        pthread_mutex_unlock(&m_paginasDisponibles);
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