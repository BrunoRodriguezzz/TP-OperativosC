#include <utils/conexiones.h>

#define PUERTO "4701"

int crearConexionCliente(char* ip, char* puerto) {
    struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	int socket_cliente = 0;

	socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

	// Ahora que tenemos el socket, vamos a conectarlo

	connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}

int crearConexionServidor(char* puerto) {
    int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	// Creamos el socket de escucha del servidor

	socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);

	// Asociamos el socket a un puerto
	
	setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int)); // Hacemos que varios puertos puedan ocupar el mismo socket

	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen); //Asociamos nuestro socket a un puerto

	// Escuchamos las conexiones entrantes

	listen(socket_servidor, SOMAXCONN); // Establecemos que este socket es de escucha

	freeaddrinfo(servinfo);
	// log_trace(logger, "Listo para escuchar a mi cliente");

	return socket_servidor;
}

void* crearConexionServidorHilo(void* puerto) {
	char* puertoServ;
	puertoServ = (char*) puerto;
	int socketServ = crearConexionServidor(puertoServ);
	int cliente_fd = esperarCliente(socketServ);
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
}

int esperarCliente(int socket_servidor) {
	// Aceptamos un nuevo cliente
	int socket_cliente;

	socket_cliente = accept(socket_servidor, NULL, NULL); // Esto es bloqueante, el servidor se va a quedar esperando a ese cliente.

	return socket_cliente;
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

void* imprimir_mensaje(void* arg){
	char* mensaje = (char*) arg;
	printf("Hilo: %s\n", mensaje);
	pthread_exit(NULL);
}

void terminar_programa(int conexion, t_log* logger, t_config* config)
{
	/* Y por ultimo, hay que liberar lo que utilizamos (conexion, log y config) 
	  con las funciones de las commons y del TP mencionadas en el enunciado */
	log_destroy (logger);
	config_destroy (config);
    liberar_conexion(conexion);
}

bool client_handshake(int fd_conexion) { // Devuelve True si sale bien
	size_t bytes;

	int32_t handshake = 1;
	int32_t result;

	bytes = send(fd_conexion, &handshake, sizeof(int32_t), 0);
	bytes = recv(fd_conexion, &result, sizeof(int32_t), MSG_WAITALL);

	return result == 0;
}

bool server_handshake(int fd_conexion) { // Devuelve True si sale bien
	size_t bytes;

	int32_t handshake;
	int32_t resultOk = 0;
	int32_t resultError = -1;

	bytes = recv(fd_conexion, &handshake, sizeof(int32_t), MSG_WAITALL);
	if (handshake == 1) {
		bytes = send(fd_conexion, &resultOk, sizeof(int32_t), 0);
		return true;
	} else {
		bytes = send(fd_conexion, &resultError, sizeof(int32_t), 0);
		return false;
	}
}