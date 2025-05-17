#include "memoria_peticiones.h"



void inicializar_semaforo(sem_t sem, int param_inicializador) {
    sem_init(&sem, 0, param_inicializador);
}

int server_escuchar(int server_socket) {
    int cliente_socket = esperarCliente(server_socket);
    int* socket_cliente = malloc(sizeof(int));
    *socket_cliente = cliente_socket;

    inicializar_semaforo(sem_lectura_archivo, 1);

    if (cliente_socket != -1) {
        
        log_info(logger, "Se conectó un cliente - FD: %d", cliente_socket);

        pthread_t hilo;
        pthread_create(&hilo, NULL, (void*) procesar_conexion, (void*) socket_cliente);
        pthread_detach(hilo);
        return 1;
    }
    
    return 0;
}

void* procesar_conexion(void* arg) {
    int cliente_fd = *(int*) arg;
    free(arg); // libera el malloc del main

    t_list* lista;

	while (1) {
        int cod_op = recibir_operacion(cliente_fd);
        
        switch (cod_op) {
            case MENSAJE:
                recibir_mensaje(cliente_fd);
                break;
            case PAQUETE:
                lista = recibir_paquete(cliente_fd);
                log_info(logger, "Me llegaron los siguientes valores:\n");
                list_iterate(lista, (void*) iterator);
                break;
            case LEER_ARCHIVO:
                sem_wait(&sem_lectura_archivo);          // bloquea el acceso
                leer_archivo(cliente_fd);                // lee el archivo
                sem_post(&sem_lectura_archivo);          // libera el acceso
                break;
            case PEDIDO_INSTRUCCION:
                pcb* PCB = recibirPCB(cliente_fd); //DEVUELVE PCB
                int pid = PCB->PID; //obtengo el pid del pcb
                enviar_instruccion_a_cpu(cliente_fd, pid);
                break;
            case SOLMEMORIAKERNEL:
                int rta = procesar_solicitud_memoria(cliente_fd);
                enviar_respuesta_a_kernel(cliente_fd, rta);
                break;
            case -1:
                log_error(logger, "El cliente se desconecto. Terminando servidor");
                pthread_exit((void*)EXIT_FAILURE);
                break;
            default:
                log_warning(logger, "Operacion desconocida.");
                pthread_exit((void*)EXIT_FAILURE);
                break;
            }
        }
	return 0;

}


int procesar_solicitud_memoria(int cliente_fd){
    log_info(logger, "Recibí un pedido de espacio de memoria");

    t_list* lista = recibir_paquete(cliente_fd);
    //int tamanio = *(int*) list_get(lista, 0);    OTRA FORMA DE HACERLO
    int tamanio; 
    memcpy(&tamanio, list_get(lista, 0), sizeof(int));
    list_destroy(lista);

    log_info(logger, "El cliente pidió %d bytes de memoria", tamanio);

    if(config_memoria->tam_memoria >= tamanio){
        log_info(logger, "Hay suficiente memoria disponible");
        return 1;
    }
    else{
        log_warning(logger, "No hay suficiente memoria disponible");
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

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}
