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
    // Creo el paquete
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = HANDSHAKE;
    int tamanio = strlen(identificador) + 1;
    agregar_a_paquete(paquete, identificador, tamanio);
    // Envio el paquete
    enviar_paquete(paquete, socketKernel);
    // Elimino el paquete
    eliminar_paquete(paquete);
    // Espero la respuesta
    int respuesta;
    recv(socketKernel, &respuesta, sizeof(int), MSG_WAITALL);
    // Devuelvo la respuesta 1 bien, -1 mal
    return respuesta;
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