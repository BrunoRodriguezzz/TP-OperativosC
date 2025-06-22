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

void iniciarConexionesKernel() {
    // Creo los sockets servidor
    server_fd_dispatch  = crearConexionServidor(configKernel->puerto_escucha_dispatch);
    server_fd_interrupt = crearConexionServidor(configKernel->puerto_escucha_interrupt);
    server_fd_io        = crearConexionServidor(configKernel->puerto_escucha_io);

    // Inicializo diccionarios
    conexionesCPUDispatch   = dictionary_create();
    conexionesCPUInterrupt  = dictionary_create();
    conexionesIO            = dictionary_create();

    log_info(loggerKernel, "Servidor listo para recibir conexiones de CPU y IO");

    pthread_t hiloDispatch, hiloInterrupt, hiloIO;
    pthread_create(&hiloDispatch,  NULL, (void*) recibirConexionesDispatch,  NULL);
    pthread_create(&hiloInterrupt, NULL, (void*) recibirConexionesInterrupt, NULL);
    pthread_create(&hiloIO,        NULL, (void*) recibirConexionesIO,      NULL);

    pthread_detach(hiloDispatch);
    pthread_detach(hiloInterrupt);
    pthread_detach(hiloIO);
}

void* recibirConexionesDispatch(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_dispatch);
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "CPU Dispatch conectada, ID: %s", identificador);

        t_conexionCPU* cpu = malloc(sizeof(t_conexionCPU));
        cpu->conexion      = cliente_fd;
        cpu->libre         = true;
        cpu->pidEjecutando = -1;
        cpu->identificador = identificador;
        dictionary_put(conexionesCPUDispatch, identificador, cpu);

        sem_post(&CPU_disponible);
    }
}

void* recibirConexionesInterrupt(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_interrupt);
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "CPU Interrupt conectada, ID: %s", identificador);

        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        dictionary_put(conexionesCPUInterrupt, identificador, fd_ptr);
        // No se crea hilo: solo se envían interrupciones
    }
}

void* recibirConexionesIO(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_io);
        log_debug(loggerKernel, "I/O conectada");
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "Instancia I/O ID: %s", identificador);

        // Registro la nueva instancia en el manejador de I/O
        registrarInstanciaIo(cliente_fd, identificador);
    }
}

bool solicitarEspacioMemoria(int tamanio) { // Cada conexión es efímera
    log_debug(loggerKernel, "Solicitando espacio memoria: %d", tamanio);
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
        list_destroy(lst);
        ok = (r == 1);
        if (!ok) log_error(loggerKernel, "Memoria denegada (rta=%d)", r);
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

void cerrarConexionesKernel() {
    close(server_fd_dispatch);
    close(server_fd_interrupt);
    close(server_fd_io);
    dictionary_destroy_and_destroy_elements(conexionesCPUDispatch,  (void*) close);
    dictionary_destroy_and_destroy_elements(conexionesCPUInterrupt, (void*) close);
    // I/O gestionado en manejoIo, no se destruye acá
}

void inicializarKernel() {
    inicializarDiccionarioEstados();
    iniciar_config_kernel();
    iniciar_manejoIo();
    iniciarConexionesKernel();
    inicializarSemaforos();
    // Inicio del planificador de corto plazo...
}
