#ifndef PEDIDOSIO_H_
#define PEDIDOSIO_H_

#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>

typedef struct {
    int PID;
    int tiempo;
    int socket_cpu; // para notificar a cpu la respuesta
} t_pedido_io;

t_pedido_io* crear_pedido_io(int pid, int tiempo, int socket_cpu);
void destruir_pedido_io(t_pedido_io* pedido);
void enviar_pedido_io(t_pedido_io* pedido, int socket);
t_pedido_io* recibir_pedido_io(int conexion);

#endif /* PEDIDOSIO_H_ */