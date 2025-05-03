#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/conexiones.h>
#include <utils/logger.h>

// void envio_string(char* mensaje, int socket_cliente)
// {
//     t_paquete* paquete = malloc(sizeof(t_paquete));
//     int tam = strlen(mensaje) +1;
// 	int bytes_enviados = send(socket_cliente, mensaje, tam, 0);
//     if (bytes_enviados <0){
//         perror("No se pudo enviar el mensaje")
//     }
// }

// void envio_int(int mensaje, int socket_cliente)
// {
//     int tam = sizeof(int);
// 	int bytes_enviados = send(socket_cliente, mensaje, tam, 0);
//     if (bytes_enviados <0){
//         perror("No se pudo enviar el mensaje")
//     }
// }

// Para qué hacemos envio_int y envio_string

void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}

void recibir_mensaje(int socket_cliente) {
	int size;
	char* buffer = recibir_buffer(&size, socket_cliente);
	log_info(logger, "Me llego el mensaje %s", buffer);
	free(buffer);
}

int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}

int enviar_identificador_a_kernel(char* id_cpu, int socket_kernel) {
    t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = HANDSHAKE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, id_cpu, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);

    log_info(logger, "Handshake enviado al Kernel con ID: %s", id);

	int result;
	recv(socket_kernel, &result, sizeof(int), MSG_WAITALL);

	return result;
}

void enviarPCB_a_memoria(pcb* pcb_resultado, int socket_memoria) {
    enviarPCB(socket_memoria, pcb_resultado);
    log_info(logger, "Se envió el PCB (PID: %d, PC: %d) a Memoria", pcb_resultado->PID, pcb_resultado->PC);
}
