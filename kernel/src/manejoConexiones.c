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
        int id = *(int*)identificador;
        char* identificador_str = malloc(12);
        sprintf(identificador_str, "%d", id);
        t_conexionCPU* cpu = crearConexionCPU(cliente_fd, identificador_str);
        pthread_mutex_lock(&lista_CPU);
        dictionary_put(conexionesCPUDispatch, identificador_str, cpu);
        pthread_mutex_unlock(&lista_CPU);
        free(identificador);
        sem_post(&CPU_disponible);
    }
}


void* recibirConexionesInterrupt(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_interrupt);
        char* identificador = handshakeKernelCPU(cliente_fd);
        int id = *(int*)identificador;
        char* identificador_str = malloc(12);
        sprintf(identificador_str, "%d", id);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        pthread_mutex_lock(&lista_CPU_Interrupt);
        dictionary_put(conexionesCPUInterrupt, identificador_str, fd_ptr);
        pthread_mutex_unlock(&lista_CPU_Interrupt);
        free(identificador);
    }
}

void* recibirConexionesIO(void* arg) {
    while (1) {
        int cliente_fd = esperarCliente(server_fd_io);
        char* identificador;
        handshakeKernel(cliente_fd, &identificador);
        // Registro la nueva instancia en el manejador de I/O
        registrarInstanciaIo(cliente_fd, identificador);
        free(identificador); // ! Revisar si es correcto liberar el identificador acá
    }
}

void cerrarConexionesKernel() { //TODO: VER COMO CERRAR KERNEL
    close(server_fd_dispatch);
    close(server_fd_interrupt);
    close(server_fd_io);
    dictionary_destroy_and_destroy_elements(conexionesCPUDispatch, free);
    dictionary_destroy_and_destroy_elements(conexionesCPUInterrupt, free);
    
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
