#include "conexionesKernel.h"

int server_fd_dispatch;
int server_fd_interrupt;
int server_fd_io;

t_dictionary* conexionesCPUDispatch;
t_dictionary* conexionesCPUInterrupt;
t_dictionary* conexionesIO;

int server_handshake(int socket_cliente){ // Saque el int id_esperado porque no lo usaba
    int op_code = recibir_operacion(socket_cliente); 
    if(op_code != HANDSHAKE){
        return -1
    } //Se fija que el codigo de operación que reciba del cliente sea una petición de handshake
    int size;
    void* buf = recibir_buffer(&size, socket_cliente);
    if(!buf){
        return -1
    } //Chequea que el servidor haya recibido los datos del buffer y que no haya habido un error en el medio

    int module_id;
    memcpy(&module_id, buf, sizeof(module_id)); // Me copio el module_id del cliente
    free(buf);

    t_paquete* respuesta = crear_paquete(); 
    resp -> codigo_operacion = HANDSHAKE_ACK; 
    agregar_a_paquete(resp, &module_id, sizeof(module_id));
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp); // Creo un paquete para enviarle al cliente confirmando que el handshake está OK

    return module_id // Devuelvo el ID del cliente   
}

void iniciarConexionesKernel() {
    // Creo las conexiones
    server_fd_dispatch = crearConexionServidor(configKernel->puerto_escucha_dispatch);
    server_fd_interrupt = crearConexionServidor(configKernel->puerto_escucha_interrupt);
    server_fd_io = crearConexionServidor(configKernel->puerto_escucha_io);

    // Creo los diccionarios
    conexionesCPUDispatch = dictionary_create();
    conexionesCPUInterrupt = dictionary_create();
    conexionesIO = dictionary_create();

    log_info(logger, "Servidor listo para recibir conexiones de CPU y IO");

    pthread_t hiloCPUDispatch, hiloCPUInterrupt, hiloIO;

    pthread_create(&hiloCPUDispatch, NULL, (void*) recibirConexionesDispatch, NULL);
    pthread_create(&hiloCPUInterrupt, NULL, (void*) recibirConexionesInterrupt, NULL);
    pthread_create(&hiloIO, NULL, (void*) recibirConexionesIO, NULL);

    // No me importa guardar la referencia, porque no voy a esperar a que terminen
    pthread_detach(hiloCPUDispatch);
    pthread_detach(hiloCPUInterrupt);
    pthread_detach(hiloIO);
}

void recibirConexionesDispatch() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_dispatch); // Bloqueante, por lo que el while no se ejecute todo el tiempo.
        char* identificador; // Lo recibo de alguna manera con el handshake
        //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        dictionary_put(conexionesCPUDispatch, identificador, cliente_fd); // Agrego al diccionario
        pthread_t hiloCPU;
        pthread_create(&hiloCPU, NULL, (void*) atenderCPU, cliente_fd); // Le paso el socket al hilo
        pthread_detach(hiloCPU); // Así no te importa guardar la referencia
    }
}

void recibirConexionesInterrupt() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_interrupt); // Bloqueante, por lo que el while no se ejecute todo el tiempo.
        char* identificador; // Lo recibo de alguna manera con el handshake
        //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        dictionary_put(conexionesCPUInterrupt, identificador, cliente_fd); // Agrego al diccionario
        // No hago un hilo para el interrupt porque no recibo mensajes, solo envio interrupciones.
    }
}

void recibirConexionesIO() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_interrupt); // Bloqueante, por lo que el while no se ejecute todo el tiempo.
        char* identificador; // Lo recibo de alguna manera con el handshake
        //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        dictionary_put(conexionesIO, identificador, cliente_fd); // Agrego al diccionario
        pthread_t hiloCPU;
        pthread_create(&hiloCPU, NULL, (void*) atenderIO, cliente_fd); // Le paso el socket al hilo
        pthread_detach(hiloCPU); // Así no te importa guardar la referencia
    }
}

void* atenderCPU(void* arg) {
    int cliente_fd = (int) arg; // Lo casteo como INT
    while (1) {
        // Esperás instrucciones, como: "PID terminado", "pedido de I/O", etc.
        int codigoOperacion;
        if (recv(cliente_fd, &codigoOperacion, sizeof(int), 0) <= 0) {
            log_error(logger, "CPU desconectada");
            close(cliente_fd);
            return;
        }

        // Procesás lo que mandó ese CPU
        // switch (codigoOperacion) {
        //     case FINALIZO_PROCESO:
        //         // Hacer algo
        //         break;
        //     case SOLICITUD_IO:
        //         // Hacer otra cosa
        //         break;
        //     // etc...
        // }
    }
}

void* atenderIO(void* arg) {
    int cliente_fd = (int) arg; // Lo casteo como INT
    while (1) {
        int codigoOperacion;
        if (recv(cliente_fd, &codigoOperacion, sizeof(int), 0) <= 0) {
            log_error(logger, "IO desconectada");
            close(cliente_fd);
            return;
        }
    }
}

void cerrarConexionesKernel() { 
    // Cierro los sockets de los servidores
    close(server_fd_dispatch);
    close(server_fd_interrupt);
    close(server_fd_io);

    // Cierro los sockets de los clientes
    dictionary_destroy_and_destroy_elements(conexionesCPUDispatch, (void*) close);
    dictionary_destroy_and_destroy_elements(conexionesCPUInterrupt, (void*) close);
    dictionary_destroy_and_destroy_elements(conexionesIO, (void*) close); // Quizas no haga falta, revisar cuando se trabaje con IO
}