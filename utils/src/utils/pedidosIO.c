#include <utils/pedidosIO.h>

t_pedido_io* crear_pedido_io(int pid, int tiempo, int socket_cpu) {
    t_pedido_io* pedido = malloc(sizeof(t_pedido_io));
    if (!pedido) {
        return NULL; // Error al asignar memoria
    }
    pedido->PID = pid;
    pedido->tiempo = tiempo;
    pedido->socket_cpu = socket_cpu;
    return pedido;
}

void destruir_pedido_io(t_pedido_io* pedido) {
    if (pedido) {
        free(pedido);
    }
}

void enviar_pedido_io(t_pedido_io* pedido, int socket) {
    if (pedido != NULL) {
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = PEDIDO_IO;
        agregar_a_paquete(paquete, &(pedido->PID), sizeof(int));
        agregar_a_paquete(paquete, &(pedido->tiempo), sizeof(int));
        enviar_paquete(paquete, socket);
        eliminar_paquete(paquete);
    }
}

t_pedido_io* recibir_pedido_io(int conexion) {
    t_list* elementosPedido = recibir_paquete(conexion);
    if(list_is_empty(elementosPedido)) {
        return NULL; // No hay elementos en la lista
    }

    t_pedido_io* nuevoPedido = malloc(sizeof(t_pedido_io));
    if(nuevoPedido == NULL) { //Algo salio mal
        return NULL;
    }

    memcpy(&nuevoPedido->PID, list_get(elementosPedido, 0), sizeof(int));
    memcpy(&nuevoPedido->tiempo, list_get(elementosPedido, 1), sizeof(int));
    list_destroy_and_destroy_elements(elementosPedido, free);
    return nuevoPedido;
}