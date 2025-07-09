#ifndef PAQUETES_H_
#define PAQUETES_H_

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<commons/collections/list.h>
#include<utils/conexiones.h>
#include<utils/logger.h>

typedef enum
{
	MENSAJE,  //arranca en cero
	PAQUETE,
	PCB,
	PEDIDO_PCB,
	HANDSHAKE,
	HANDSHAKE_ACK,
	SOLMEMORIAKERNEL,
	RTAMEMORIAKERNEL,
	INSTRUCCION,
	LEER_ARCHIVO,
	PEDIDO_INSTRUCCION,
	PEDIDO_IO,
	FINPROCESO,
	SWAP_OUT,
	SWAP_IN,

	// === CPU ↔ KERNEL ===
	IO,
	IO_RESPONSE,
	INIT_PROC,
	DUMP_MEMORY,
	EXIT,
	INTERRUPCION,

	// === CPU ↔ MEMORIA ===
	PEDIDOS_DE_CPU,
	PEDIDO_CANT_ENTRADAS_A_TABLA,
	OP_PEDIR_TABLA_NIVEL_1,
	OP_RESPUESTA_TABLA_NIVEL_1,
	OP_PEDIR_TABLA_SIGUIENTE,
	OP_RESPUESTA_TABLA_SIGUIENTE,
	OP_PEDIR_FRAME,
	OP_RESPUESTA_FRAME,
	OP_WRITE_MEMORIA,
	OP_RTA_WRITE,
	OP_READ_MEMORIA,
	OP_RTA_READ,
	OP_PEDIR_FRAME_FINAL

}op_code;


typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

t_paquete* crear_paquete(void);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void agregar_a_paquete_string(t_paquete* paquete, const char* valor,int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
t_list* recibir_paquete(int socket_cliente);
void* serializar_paquete(t_paquete* paquete, int bytes);
void* recibir_buffer(int* size, int socket_cliente);
void crear_buffer(t_paquete* paquete);
void eliminar_buffer(t_buffer* buffer);
void iterator(char* value);

#endif