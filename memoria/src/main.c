#include "main.h"

void* servidorMemoria(void* server_fd);

int main(int argc, char* argv[]) {
	char* puertoMEM;
    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
	t_config* configMEM = iniciar_config("memoria.config");
	puertoMEM = config_get_string_value(configMEM, "PUERTO_ESCUCHA");
    int server_fd = crearConexionServidor(puertoMEM); //
	log_info(logger, "Servidor listo para recibir al cliente");

	pthread_t hiloKernel, hiloCPU; //

	int* fd_kernel = malloc(sizeof(int));
    *fd_kernel = server_fd;
    pthread_create(&hiloKernel, NULL, servidorMemoria, (void*) fd_kernel);


	int* fd_cpu = malloc(sizeof(int));
    *fd_cpu = server_fd;
    pthread_create(&hiloCPU, NULL, servidorMemoria, (void*) fd_cpu);

    pthread_join(hiloKernel, NULL);
    pthread_join(hiloCPU, NULL);

    return 0;
}

void* servidorMemoria(void* arg) {
  
  int server_fd = *(int*) arg;
    free(arg); // libera el malloc del main

    int cliente_fd = esperarCliente(server_fd);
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
        case PCB:
            pcb* pcbRecibido = recibirPCB(cliente_fd);
            char* clavePID = string_itoa(pcbRecibido->PID);
            log_info(logger, "PID recibido: %s", clavePID);
            free(clavePID);
            break;
        case -1:
            log_error(logger, "El cliente se desconecto. Terminando servidor");
            pthread_exit((void*)EXIT_FAILURE);  
            break;
        default:
            log_warning(logger, "Operacion desconocida. No quieras meter la pata");
            break;
    	}
	}
	return 0;
}