#include "conexionesKernel.h"

int server_fd_dispatch;
int server_fd_interrupt;
int server_fd_io;

t_dictionary* conexionesCPUDispatch;
t_dictionary* conexionesCPUInterrupt;
t_dictionary* conexionesIO;

int handshakeKernel(int socket_cliente, char** identificador) {
    int op_code = recibir_operacion(socket_cliente);
    if (op_code != HANDSHAKE) {
        int error = -1;
        send(socket_cliente, &error, sizeof(int), 0); // Envio un error al cliente
        return -1;
    }

    // Consigo el identificador del cliente
    int size;
    void* buffer = recibir_buffer(&size, socket_cliente);
    if (!buffer) {
        return -1; // Error al recibir el buffer
    }

    // Reservo memoria para el identificador y copio el contenido
    *identificador = malloc(size + 1); // +1 para el \0
    if (!(*identificador)) {
        free(buffer);
        return -1;
    }
    memcpy(*identificador, buffer, size);
    (*identificador)[size] = '\0';
    free(buffer);

    // Envío respuesta de éxito
    int resultOK = 1;
    send(socket_cliente, &resultOK, sizeof(int), 0);

    return 1;
}

char* handshakeKernelCPU(int socket_cliente) {
    int op_code = recibir_operacion(socket_cliente);
    if (op_code != HANDSHAKE) {
        int error = -1;
        send(socket_cliente, &error, sizeof(int), 0); // Envio un error al cliente
        return NULL;
    }
    
    int resultOK = 1;
    t_list* respuesta = recibir_paquete(socket_cliente);
    char* id = list_get(respuesta, 0);
    if (id == NULL) {
        log_error(loggerKernel, "Error al recibir el identificador del cliente");
        list_destroy_and_destroy_elements(respuesta, free); // Libero la lista y sus elementos
        resultOK = -1;
        return NULL;
    }

    char* id_copy = strdup(id);
    list_destroy_and_destroy_elements(respuesta, free); // Libero la lista y sus elementos
    send(socket_cliente, &resultOK, sizeof(int), 0);

    return id_copy;
}

t_conexionCPU* crearConexionCPU(int cliente_fd, char* identificador) {
    t_conexionCPU* cpu = malloc(sizeof(t_conexionCPU));
    cpu->conexion = cliente_fd;
    cpu->libre = true;
    cpu->pidEjecutando = -1;
    cpu->identificador = identificador;
    sem_init(&cpu->semaforo, 0, 1); // Inicializo el semáforo para la conexión CPU
    return cpu;
}

bool solicitarEspacioMemoria(int tamanio) { // Cada conexión es efímera
    int conn = crearConexionMemoria();
    if (conn == -1) {
        log_error(loggerKernel, "No se pudo conectar a la memoria");
        return false;
    }
    t_paquete* pkt = crear_paquete();
    pkt->codigo_operacion = SOLMEMORIAKERNEL;
    agregar_a_paquete(pkt, &tamanio, sizeof(int));
    enviar_paquete(pkt, conn);
    eliminar_paquete(pkt);

    int op = recibir_operacion(conn);
    bool ok = false;
    if (op == RTAMEMORIAKERNEL) {
        t_list* lst = recibir_paquete(conn);
        int r;
        memcpy(&r, list_get(lst,0), sizeof(int));
        list_destroy_and_destroy_elements(lst, free);
        ok = (r == 1);
    } else {
        log_error(loggerKernel, "Respuesta inesperada de memoria: %d", op);
    }
    close(conn);
    return ok;
}

int crearConexionMemoria() { // Incluye handshake
    int conn = crearConexionCliente(configKernel->ip_memoria, configKernel->puerto_memoria);
    if (conn == -1) {
        log_error(loggerKernel, "Error al conectar con memoria");
        return -1;
    }
    return conn;
}