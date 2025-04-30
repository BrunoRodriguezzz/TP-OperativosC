include "comunicaciones.h"

void solicitarPCB(socket_cliente){
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_PCB;

    enviar_paquete(paquete, socket_cliente);

    pcb* PCB = deserializar_pcb(socket_cliente);

    log_info(logger, "PCB recibido: PID: %d, PC: %d", pcb_resultado->PID, pcb_resultado->PC);
}

pcb* deserializar_pcb(socket_cliente){
    pcb* pcb = malloc(sizeof(pcb));
    int offset = 0;
    int size = 0;

    void* buffer = recibir_buffer(&size, socket_cliente);

    if(buffer == NULL) {
        log_error(logger, "Error al recibir el PCB del socket %d", socket_cliente);

        free(pcb);
        free(buffer);
        return NULL;
    }

    memcpy(&pcb->PID, buffer + offset, sizeof(int));
    offset += sizeof(int);
    memcpy(&pcb->PC, buffer + offset, sizeof(int));
    offset += sizeof(int);

    free(buffer);

    return pcb;
}