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
        case SOLMEMORIAKERNEL:
            log_info(logger, "Recibi un pedido de memoria");

            // Ejemplo de recibir mensaje
            t_list* lista = list_create();
            lista = recibir_paquete(cliente_fd);
            int tamanio;
            memcpy(&tamanio, list_get(lista, 0), sizeof(int));
            list_destroy(lista);
            
            log_info(logger, "El cliente pidio %d bytes de memoria", tamanio);
            // Envio la respuesta al cliente
            t_paquete* paquete = crear_paquete();
            paquete->codigo_operacion = RTAMEMORIAKERNEL;
            int rta = 1; // 1 = OK, 0 = ERROR
            agregar_a_paquete(paquete, &rta, sizeof(int));
            enviar_paquete(paquete, cliente_fd);
            eliminar_paquete(paquete);
            log_info(logger, "Le envie la respuesta al cliente");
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
