#include "memoria_peticiones.h"

void inicializar_semaforo(sem_t sem, int param_inicializador) {
    sem_init(&sem, 0, param_inicializador);
}

int server_escuchar(int server_socket) {
    int cliente_socket = esperarCliente(server_socket);
    int* socket_cliente = malloc(sizeof(int));
    *socket_cliente = cliente_socket;

    if (cliente_socket != -1) {
        pthread_t hilo;
        pthread_create(&hilo, NULL, (void*) procesar_conexion, (void*) socket_cliente);
        pthread_detach(hilo);
        return 1;
    }
    return 0;
}

void* procesar_conexion(void* arg) {
    int cliente_fd = *(int*) arg;
    sem_t sem_lectura_archivo;
    inicializar_semaforo(sem_lectura_archivo, 1); 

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
            /*case SOLMEMORIAKERNEL:
                procesar_solicitud_memoria(cliente_fd);
                break;*/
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
/*
void procesar_solicitud_memoria(int cliente_fd) {
    log_info(logger, "Recibí un pedido de espacio de memoria");

    t_list* lista = recibir_paquete(cliente_fd);
    int tamanio;
    memcpy(&tamanio, list_get(lista, 0), sizeof(int));
    list_destroy(lista);

    log_info(logger, "El cliente pidió %d bytes de memoria", tamanio);

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = RTAMEMORIAKERNEL;

    int rta;

    if (tamanio <= memoria_disponible_mock) {
        memoria_disponible_mock -= tamanio; // Reservo memoria
        rta = 1; // OK
        log_info(logger, "Memoria disponible ahora: %d bytes", memoria_disponible_mock);
    } else {
        rta = 0; // ERROR
        log_warning(logger, "No hay suficiente memoria disponible");
    }

    agregar_a_paquete(paquete, &rta, sizeof(int));
    enviar_paquete(paquete, cliente_fd);
    eliminar_paquete(paquete);

    log_info(logger, "Respuesta enviada al cliente");
}

*/