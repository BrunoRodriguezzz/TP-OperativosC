#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>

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



// void* servidorMemoria(void* server_fd);

// int main(int argc, char* argv[]) {
// 	char* puertoMEM;
//     logger = log_create("memoria_log.log", "SERVIDOR_MEMORIA", 1, LOG_LEVEL_DEBUG);
// 	t_config* configMEM = iniciar_config("memoria.config");
// 	puertoMEM = config_get_string_value(configMEM, "PUERTO_ESCUCHA");
//     int server_fd = crearConexionServidor(puertoMEM);
// 	log_info(logger, "Servidor listo para recibir al cliente");

// 	pthread_t hiloKernel, hiloCPU;
// 	int iret1, iret2;

// 	pthread_create(&hiloKernel, NULL, servidorMemoria, (void*) server_fd);
// 	pthread_create(&hiloCPU, NULL, servidorMemoria, (void*) server_fd);
// 	pthread_join(hiloKernel, &iret1);
// 	pthread_join(hiloCPU, &iret2);

// 	return 0;
// }

// void* servidorMemoria(void* server_fd) {
// 	int cliente_fd = esperarCliente(server_fd);

// 	t_list* lista;
// 	while (1) {
// 		int cod_op = recibir_operacion(cliente_fd);
// 		switch (cod_op) {
// 		case MENSAJE:
// 			recibir_mensaje(cliente_fd);
// 			break;
// 		case PAQUETE:
// 			lista = recibir_paquete(cliente_fd);
// 			log_info(logger, "Me llegaron los siguientes valores:\n");
// 			list_iterate(lista, (void*) iterator);
// 			break;
// 		case -1:
// 			log_error(logger, "el cliente se desconecto. Terminando servidor");
// 			return EXIT_FAILURE;
// 		default:
// 			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
// 			break;
// 		}
// 	}

// 	return 0;
// }


// #include <stdio.h>
// #include <stdlib.h>
// #include <pthread.h>
// void* print_message(void* ptr );
// main() {
// 	pthread_t hilo1, hilo2;
// 	char* message1 = "Hilo 1";
// 	char* message2 = "HIlo 2";
// int iret1, iret2;

// 	pthread_create(&hilo1, NULL, print_message, (void*) message1);
// 	pthread_create(&hilo2, NULL, print_message, (void*) message2);
// 	pthread_join(hilo1, &iret1);
// 	pthread_join(hilo2, &iret2);
	
// 	printf(“Hilo 1 devuelve: %d\n", iret1);
// 	printf(“Hilo 2 devuelve: %d\n", iret2);
// 	exit(0);
// }

// void* print_message(void* ptr) {
// char* message;
// message = (char*) ptr;
// printf("%s \n", message);
// }
