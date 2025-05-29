#include <conexionesIO.h>

int socketKernel;

void iniciar_conexiones_io(char* identificador) {
    socketKernel = crearConexionCliente(configIO->ipKernel, configIO->puertoKernel);
    if (socketKernel == -1) {
        log_error(logger, "No se pudo conectar al Kernel");
        exit(EXIT_FAILURE);
    }
    int respuesta = realizarHandshake(identificador);
    if (respuesta == 1) {
    log_info(logger, "Handshake exitoso");
    esperarPeticionesKernel();
    } else {
    log_info(logger, "No se pudo realizar el handshake con el Kernel");
    close(socketKernel);
}
    int rta = 1;
    send(socketKernel, &rta, sizeof(int), 0); // Simulando un handshake exitoso
    esperarPeticionesKernel();
}

int realizarHandshake(char* identificador) { //TODO el kernel recibe cod_op = -1 
    t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = HANDSHAKE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(identificador) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, identificador, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socketKernel, a_enviar, bytes, 0);
	free(a_enviar);
	eliminar_paquete(paquete);

	int result;
	recv(socketKernel, &result, sizeof(int), MSG_WAITALL);
    return result; // Devuelve 1 si el handshake fue exitoso, -1 si falló
}

void esperarPeticionesKernel() {
    while (1) {
        int cod_op = recibir_operacion(socketKernel);
        switch (cod_op) {
            case PEDIDO_IO: {
                t_pedido_io* pedido = recibir_pedido_io(socketKernel);
                if (pedido != NULL) {
                    log_info(logger, "Recibido pedido de IO: PID: %d, Tiempo: %d", pedido->PID, pedido->tiempo);
                    usleep(pedido->tiempo);
                    log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", pedido->PID, pedido->tiempo);
                    usleep(pedido->tiempo);
                    log_info(logger, "## PID: %d - Fin de IO", pedido->PID);

                    send(socketKernel, &(pedido->PID), sizeof(int), 0); // Envio el PID de vuelta al kernel, implicando que el IO terminó
                    destruir_pedido_io(pedido);
                } else {
                    log_error(logger, "Error al recibir el pedido de IO");
                }
                break;
            }
            default:
                log_error(logger, "Código de operación desconocido: %d", cod_op);
                break;
        }
    }
}