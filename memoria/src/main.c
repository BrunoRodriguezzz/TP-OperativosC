#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>

void* servidorMemoria(void* server_fd);

int main(char* argv) {
	char* puertoMEM;
    logger = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_DEBUG);
    
	t_config* configMEM = iniciar_config("memoria.config");
	puertoMEM = config_get_string_value(configMEM, "PUERTO_ESCUCHA");

    int fd_memoria = crearConexionServidor(puertoMEM);
	//log_info(logger, "Servidor listo para recibir al cliente");
    while (server_escuchar(fd_memoria));

    return 0;
}

int server_escuchar(int server_socket) {
    int cliente_socket = esperar_cliente(server_socket);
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
    free(arg); // libera el malloc del main

    //int cliente_fd = esperarCliente(server_fd);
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
        case ARCHIVO;

            break;
        case PEDIDO_INTRUCCION:
            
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
