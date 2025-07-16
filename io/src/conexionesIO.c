#include <conexionesIO.h>

int socketKernel;

void iniciar_conexiones_io(char* identificador) {
    // 1) Conecto con el Kernel
    socketKernel = crearConexionCliente(configIO->ipKernel,
                                        configIO->puertoKernel);
    if (socketKernel < 0) {
        log_error(logger, "No se pudo conectar al Kernel");
        exit(EXIT_FAILURE);
    }

    // 2) Handshake: uso tu función existente
    int ok = realizarHandshake(identificador);
    if (ok != 1) {
        log_error(logger, "Handshake I/O falló (ret=%d)", ok);
        close(socketKernel);
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Handshake I/O exitoso");

    // 3) Ahora sí entro al loop de peticiones
    esperarPeticionesKernel();
}

int realizarHandshake(char* identificador) {

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = HANDSHAKE;
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = strlen(identificador) + 1;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    memcpy(paquete->buffer->stream, identificador, paquete->buffer->size);

    int bytes = paquete->buffer->size + 2 * sizeof(int);
    void* a_enviar = serializar_paquete(paquete, bytes);

    int total_enviados = 0;
    while (total_enviados < bytes) {
        int n = send(socketKernel,
                     (char*)a_enviar + total_enviados,
                     bytes - total_enviados,
                     0);
        if (n < 0) {
            log_error(logger,
              "I/O Handshake: error en send()");
            free(a_enviar);
            eliminar_paquete(paquete);
            return -1;
        }
        total_enviados += n;
    }
    free(a_enviar);
    eliminar_paquete(paquete);

    // 4) Recibo la respuesta del Kernel 
    int result;
    ssize_t rec = recv(socketKernel,
                       &result,
                       sizeof(result),
                       MSG_WAITALL);
    if (rec != sizeof(result)) {
        log_error(logger,
                  "I/O Handshake: recv respuesta falló (recibió %zd bytes)",
                  rec);
        return -1;
    }
    return result; // 1 = OK, -1 = fallo
}

void esperarPeticionesKernel(void) {
    while (1) {
        int cod_op = recibir_operacion(socketKernel);
        switch (cod_op) {
            case PEDIDO_IO: {
                t_pedido_io* pedido = recibir_pedido_io(socketKernel);
                if (pedido != NULL) {
                    log_info(logger, "Recibido pedido de IO: PID: %d, Tiempo: %d", pedido->PID, pedido->tiempo);
                    log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", pedido->PID, pedido->tiempo);
                    usleep(pedido->tiempo * 1000); // --> Lo transformo en mili segundos
                    log_info(logger, "## PID: %d - Fin de IO", pedido->PID);
                    t_paquete* respuesta = crear_paquete();
                    respuesta->codigo_operacion = IO_RESPONSE;
                    agregar_a_paquete(respuesta, &pedido->PID, sizeof(int));
                    enviar_paquete(respuesta, socketKernel);
                    eliminar_paquete(respuesta);
                    destruir_pedido_io(pedido);
                } else {
                    log_error(logger, "Error al recibir el pedido de IO");
                }
                break;
            }
            default:
                log_error(logger, "Código de operación desconocido: %d", cod_op);
                return;
        }
    }
}