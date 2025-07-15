#include "manejoConexiones.h"

void iniciarConexionesKernel() {
    // Creo los sockets servidor
    server_fd_dispatch = crearConexionServidor(configKernel->puerto_escucha_dispatch);
    server_fd_interrupt = crearConexionServidor(configKernel->puerto_escucha_interrupt);
    server_fd_io = crearConexionServidor(configKernel->puerto_escucha_io);

    // Inicializo diccionarios
    conexionesCPUDispatch = dictionary_create();
    conexionesCPUInterrupt = dictionary_create();
    conexionesIO = dictionary_create();

    log_info(loggerKernel, "Servidor listo para recibir conexiones de CPU y IO");

    pthread_t hiloDispatch, hiloInterrupt, hiloIO;
    pthread_create(&hiloDispatch, NULL, (void*) recibirConexionesDispatch, NULL);
    pthread_create(&hiloInterrupt, NULL, (void*) recibirConexionesInterrupt, NULL);
    pthread_create(&hiloIO, NULL, (void*) recibirConexionesIO, NULL);

    pthread_detach(hiloDispatch);
    pthread_detach(hiloInterrupt);
    pthread_detach(hiloIO);
}

void* recibirConexionesDispatch(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_dispatch);
        char* identificador = handshakeKernelCPU(cliente_fd);

        t_conexionCPU* cpu = malloc(sizeof(t_conexionCPU));
        cpu->conexion = cliente_fd;
        cpu->libre = true;
        cpu->pidEjecutando = -1;
        cpu->identificador = identificador;
        dictionary_put(conexionesCPUDispatch, identificador, cpu);
        log_debug(loggerKernel, "Nueva conexión de CPU: %s", identificador);
        sem_post(&CPU_disponible);
    }
}

void* recibirConexionesInterrupt(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_interrupt);
        char* identificador = handshakeKernelCPU(cliente_fd);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        dictionary_put(conexionesCPUInterrupt, identificador, fd_ptr);
        // No se crea hilo: solo se envían interrupciones
    }
}

void* recibirConexionesIO(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_io);
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        log_debug(loggerKernel, "Nueva conexión de I/O: %s", identificador);
        // Registro la nueva instancia en el manejador de I/O
        registrarInstanciaIo(cliente_fd, identificador);
        free(identificador); // ! Revisar si es correcto liberar el identificador acá
    }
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
