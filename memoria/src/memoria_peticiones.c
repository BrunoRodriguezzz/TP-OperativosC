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
                log_info(loggerMemoria, "Kernel Conectado - FD del socket: %d", cliente_fd);
                log_debug(loggerMemoria, "Recibí un pedido de memoria de kernel");
                int rta = procesar_solicitud_memoria(cliente_fd);
                enviar_respuesta_a_kernel(cliente_fd, rta);
                break;
            case INIT_PROC: //DESDE KERNEL
                log_info(loggerMemoria, "Kernel Conectado - FD del socket: %d", cliente_fd);
                log_debug(loggerMemoria, "Iniciando proceso");
                leer_archivo(cliente_fd); 
                log_debug(loggerMemoria, "Proceso iniciado correctamente");   
                break;
            case PEDIDO_INSTRUCCION: //DESDE CPU
                log_debug(loggerMemoria, "CPU me pidio una intruccion");
                pcb* PCB = recibirPCB(cliente_fd);
                log_debug(loggerMemoria, "recibi pcb, PID: %d PC: %d", PCB->PID, PCB->PC);
                enviar_instruccion_a_cpu(cliente_fd, PCB);
                break;
            case -1:
                log_error(loggerMemoria, "El cliente se desconecto. Terminando servidor");
                pthread_exit((void*)EXIT_FAILURE);
                break;
            default:
                log_warning(loggerMemoria, "Operacion desconocida.");
                pthread_exit((void*)EXIT_FAILURE);
                break;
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

    if(memoriaUsuario >= tamanio){
        pthread_mutex_lock(&m_memoriaUsuario);
        memoriaUsuario -= tamanio;
        pthread_mutex_unlock(&m_memoriaUsuario);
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
