#include <memoria_peticiones.h>

// void procesar_solicitud_memoria(int cliente_fd) {
//     log_info(logger, "Recibí un pedido de espacio de memoria");

//     // Recibir el paquete con el tamaño pedido
//     t_list* lista = recibir_paquete(cliente_fd);
//     int tamanio;
//     memcpy(&tamanio, list_get(lista, 0), sizeof(int));
//     list_destroy(lista);

//     log_info(logger, "El cliente pidió %d bytes de memoria", tamanio);

//     // Simular una respuesta (mock): siempre decirle que "ok"
//     t_paquete* paquete = crear_paquete();
//     paquete->codigo_operacion = RTAMEMORIAKERNEL; // Código de respuesta
//     int rta = 1; // 1 = OK
//     agregar_a_paquete(paquete, &rta, sizeof(int));

//     enviar_paquete(paquete, cliente_fd);
//     eliminar_paquete(paquete);

//     log_info(logger, "Le envié la respuesta al cliente (Mock)");
// }

void procesar_solicitud_memoria(int cliente_fd) {
    log_info(logger, "Recibí un pedido de espacio de memoria");

    t_list* lista = recibir_paquete(cliente_fd);
    int tamanio;
    memcpy(&tamanio, list_get(lista, 0), sizeof(int));
    list_destroy(lista);

    log_info(logger, "El cliente pidió %d bytes de memoria", tamanio);

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = RTAMEMORIAKERNEL;

    int rta;

    if (tamanio <= memoria_disponible_mock) {
        memoria_disponible_mock -= tamanio; // Reservo memoria
        rta = 1; // OK
        log_info(logger, "Memoria disponible ahora: %d bytes", memoria_disponible_mock);
    } else {
        rta = 0; // ERROR
        log_warning(logger, "No hay suficiente memoria disponible");
    }

    agregar_a_paquete(paquete, &rta, sizeof(int));
    enviar_paquete(paquete, cliente_fd);
    eliminar_paquete(paquete);

    log_info(logger, "Respuesta enviada al cliente");
}
