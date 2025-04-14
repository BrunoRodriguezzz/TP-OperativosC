#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>

int main(int argc, char* argv[]) {
	char* puerto;
    logger = log_create("memoria_log.log", "SERVIDOR_MEMORIA", 1, LOG_LEVEL_DEBUG);
	t_config* config = iniciar_config("memoria.config");
	puerto = config_get_string_value(config, "PUERTO_ESCUCHA");
    int server_fd = crearConexionServidor(puerto);
	log_info(logger, "Servidor listo para recibir al cliente");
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
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
    
	return EXIT_SUCCESS;
}

