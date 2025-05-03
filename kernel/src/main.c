#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include "main.h"

int server_handshake(int socket_cliente, char** identificador);

int main(int argc, char* argv[]) {
    int conexion;
	char* ip;
	char* puerto;
    int iret1, iret2, iret3;

    ///server
    logger = log_create("kernel.log", "Kernel", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabra");
    t_config* config = iniciar_config("kernel.config");

    char* puertoIO = config_get_string_value(config, "PUERTO_ESCUCHA_IO");    

    int socket_io = crearConexionServidor(puertoIO);
    int io = esperarCliente(socket_io);
    int resp;
    recv(io, &resp, sizeof(int), MSG_WAITALL); // simulo handshake

    t_pedido_io* pedidoPrueba = crear_pedido_io(1, 5000);
    enviar_pedido_io(pedidoPrueba, io);
    log_info(logger, "Pedido enviado: PID: %d, Tiempo: %d", pedidoPrueba->PID, pedidoPrueba->tiempo);
    free(pedidoPrueba);
    int idResp;
    recv(io, &idResp, sizeof(int), MSG_WAITALL);
    log_info(logger, "Recibido PID de respuesta: %d", idResp);

    return 0;
}

int server_handshake(int socket_cliente, char** identificador) {
    int op_code = recibir_operacion(socket_cliente); 
    if (op_code != HANDSHAKE) {
        int error = -1;
        log_info(logger, "Recibi codigo de operacion invalido: %d", op_code);
        send(socket_cliente, &error, sizeof(int), 0); // Envio un error al cliente
        return -1;
    }

    // Consigo el identificador del cliente
    int size;
    void* buffer = recibir_buffer(&size, socket_cliente);
    if (!buffer) {
        return -1; // Error al recibir el buffer
    }

    // Reservo memoria para el identificador y copio el contenido del buffer
    *identificador = malloc(size + 1); // +1 para el carácter nulo
    if (!(*identificador)) {
        free(buffer); // Libero el buffer si falla el malloc
        return -1;
    }
    memcpy(*identificador, buffer, size);
    (*identificador)[size] = '\0'; // Aseguro que sea un string válido
    free(buffer);

    // Envio la respuesta al cliente indicando que el handshake salió bien
    int resultOK = 1;
    send(socket_cliente, &resultOK, sizeof(int), 0);

    return 1; // Devuelvo éxito
}
