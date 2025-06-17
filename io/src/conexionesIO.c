#include "conexionesKernel.h"

int server_fd_dispatch;
int server_fd_interrupt;
int server_fd_io;

t_dictionary* conexionesCPUDispatch;
extern t_dictionary* conexionesCPUInterrupt;
extern t_dictionary* conexionesIO; // Diccionario de dispositivos I/O (manejado por manejoIo)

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

void iniciarConexionesKernel() {
    // Creo las conexiones
    server_fd_dispatch  = crearConexionServidor(configKernel->puerto_escucha_dispatch);
    server_fd_interrupt = crearConexionServidor(configKernel->puerto_escucha_interrupt);
    server_fd_io        = crearConexionServidor(configKernel->puerto_escucha_io);

    // Creo los diccionarios
    conexionesCPUDispatch   = dictionary_create();
    conexionesCPUInterrupt  = dictionary_create();
    conexionesIO            = dictionary_create();

    log_info(loggerKernel, "Servidor listo para recibir conexiones de CPU y IO");

    pthread_t hiloCPUDispatch, hiloCPUInterrupt, hiloIO;

    pthread_create(&hiloCPUDispatch, NULL, recibirConexionesDispatch, NULL);
    pthread_create(&hiloCPUInterrupt, NULL, recibirConexionesInterrupt, NULL);
    pthread_create(&hiloIO, NULL, recibirConexionesIO, NULL);

    // No me importa guardar la referencia, porque no voy a esperar a que terminen
    pthread_detach(hiloCPUDispatch);
    pthread_detach(hiloCPUInterrupt);
    pthread_detach(hiloIO);
}

void recibirConexionesDispatch() { 
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_dispatch); // Bloqueante
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "Se conecto un CPU Dispatch, ID: %s", identificador);

        t_conexionCPU* conexionCPU = malloc(sizeof(t_conexionCPU));
        conexionCPU->conexion      = cliente_fd;
        conexionCPU->libre         = true;
        conexionCPU->pidEjecutando = -1;
        conexionCPU->identificador = identificador;
        dictionary_put(conexionesCPUDispatch, identificador, conexionCPU);
        sem_post(&CPU_disponible);
    }
}

void recibirConexionesInterrupt() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_interrupt); // Bloqueante
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "Se conecto un CPU Interrupt, ID: %s", identificador);

        int* cliente_fd_ptr = malloc(sizeof(int));
        *cliente_fd_ptr     = cliente_fd;
        dictionary_put(conexionesCPUInterrupt, identificador, cliente_fd_ptr);
        // Sin hilo, solo envío interrupciones
    }
}

void recibirConexionesIO() { 
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_io); // Bloqueante
        log_debug(loggerKernel, "Se conecto un IO");
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "Se conecto una IO, ID: %s", identificador);
        // Delegar registro al manejador de I/O
        registrarInstanciaIo(cliente_fd, identificador);
    }
}

// Funciones de memoria y cierre (siguen igual)
bool solicitarEspacioMemoria(int tamanio) { ... }
int crearConexionMemoria() { ... }

void cerrarConexionesKernel() {
    close(server_fd_dispatch);
    close(server_fd_interrupt);
    close(server_fd_io);
    dictionary_destroy_and_destroy_elements(conexionesCPUDispatch, (void*)close);
    dictionary_destroy_and_destroy_elements(conexionesCPUInterrupt, (void*)close);
    // I/O es manejado por manejoIo; no se destruye aquí
}

void inicializarKernel() {
    inicializarDiccionarioEstados();
    iniciar_config_kernel();
    iniciar_manejoIo();
    iniciarConexionesKernel();
    inicializarSemaforos();
    // Inicio del Planificador de corto plazo...
}
