#include "conexionesKernel.h"

int server_fd_dispatch;
int server_fd_interrupt;
int server_fd_io;

t_dictionary* conexionesCPUDispatch;
t_dictionary* conexionesCPUInterrupt;
t_dictionary* conexionesIO;
t_dictionary* colasDeIO;

int server_handshake(int socket_cliente, char** identificador) {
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
    server_fd_dispatch = crearConexionServidor(configKernel->puerto_escucha_dispatch);
    // server_fd_interrupt = crearConexionServidor(configKernel->puerto_escucha_interrupt);
    // server_fd_io = crearConexionServidor(configKernel->puerto_escucha_io);

    // Creo los diccionarios
    conexionesCPUDispatch = dictionary_create();
    conexionesCPUInterrupt = dictionary_create();
    conexionesIO = dictionary_create();
    colasDeIO = dictionary_create();

    log_info(logger, "Servidor listo para recibir conexiones de CPU y IO");

    pthread_t hiloCPUDispatch, hiloCPUInterrupt, hiloIO;

    pthread_create(&hiloCPUDispatch, NULL, (void*) recibirConexionesDispatch, NULL);
    // pthread_create(&hiloCPUInterrupt, NULL, (void*) recibirConexionesInterrupt, NULL);
    // pthread_create(&hiloIO, NULL, (void*) recibirConexionesIO, NULL);

    // No me importa guardar la referencia, porque no voy a esperar a que terminen
    pthread_detach(hiloCPUDispatch);
    pthread_detach(hiloCPUInterrupt);
    pthread_detach(hiloIO);
}

void recibirConexionesDispatch() { // TODO: Como ahora uso el t_conexionCPU, hay q controlar si hay que actualizar otras partes del código.d
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_dispatch); // Bloqueante, por lo que el while no se ejecute todo el tiempo.
        log_info(logger, "Se conecto un CPU Dispatch");
        char* identificador; // Lo recibo de alguna manera con el handshake
        server_handshake(cliente_fd, &identificador); // Recibo el handshake y guardo todo en memoria dinamica TODO

        // Crear t_conexionCPU y guardarlo en el diccionario
        t_conexionCPU* conexionCPU = malloc(sizeof(t_conexionCPU));
        conexionCPU->conexion = cliente_fd;
        conexionCPU->libre = true; // Inicialmente está libre
        dictionary_put(conexionesCPUDispatch, identificador, conexionCPU); // Agrego al diccionario
        // TODO: Hacer un hilo para atender a la CPU Dispatch
    }
}

void recibirConexionesInterrupt() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_interrupt); // Bloqueante, por lo que el while no se ejecute todo el tiempo.
        log_info(logger, "Se conecto un CPU Interrupt");
        char* identificador; // Lo recibo de alguna manera con el handshake
        //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        dictionary_put(conexionesCPUInterrupt, identificador, cliente_fd); // Agrego al diccionario
        // No hago un hilo para el interrupt porque no recibo mensajes, solo envio interrupciones.
    }
}

void recibirConexionesIO() { 
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_io); // Bloqueante, por lo que el while no se ejecuta todo el tiempo.
        log_info(logger, "Se conecto un IO");
        char* identificador; // Lo recibo de alguna manera con el handshake
        //server_handshake(cliente_fd, CPU_DISPATCH); // TODO: Funcionaba mal hay que averiguar porque. En la rama de IO.
        if(dictionary_has_key(conexionesIO, identificador)) { // Me llego una nueva conexion de una IO que ya tengo.
            t_list* listaDeConexionesDeEsaIO = dictionary_get(conexionesIO, identificador);
            list_add(listaDeConexionesDeEsaIO, cliente_fd); // Agrego el nuevo socket a la lista de conexiones de esa IO
        }
        else {
            t_list* listaDeConexionesDeEsaIO = list_create();
            list_add(listaDeConexionesDeEsaIO, cliente_fd); // Agrego el nuevo socket a la lista de conexiones de esa IO
            dictionary_put(conexionesIO, identificador, listaDeConexionesDeEsaIO); // Agrego al diccionario esa IO que no tenia.
            t_queue* cola= queue_create(); // Creo una cola de procesos para esa IO
            dictionary_put(colasDeIO, identificador, cola); // Agrego la cola al diccionario
        }
    }
}

// void* atenderCPU(void* arg) {
//     int cliente_fd = (int) arg; // Lo casteo como INT
//     while (1) {
//         // Esperás instrucciones, como: "PID terminado", "pedido de I/O", etc.
//         int codigoOperacion;
//         if (recv(cliente_fd, &codigoOperacion, sizeof(int), 0) <= 0) {
//             log_error(logger, "CPU desconectada");
//             close(cliente_fd);
//             return;
//         }

//         // Procesás lo que mandó ese CPU
//         // switch (codigoOperacion) {
//         //     case FINALIZO_PROCESO:
//         //         // Hacer algo
//         //         break;
//         //     case SOLICITUD_IO:
//         //         // Hacer otra cosa
//         //         break;
//         //     // etc...
//         // }
//     }
// }

// void* atenderIO(void* arg) {
//     int cliente_fd = (int) arg; // Lo casteo como INT
//     while (1) {
//         int codigoOperacion;
//         if (recv(cliente_fd, &codigoOperacion, sizeof(int), 0) <= 0) {
//             log_error(logger, "IO desconectada");
//             close(cliente_fd);
//             return;
//         }
//     }
// }

bool solicitarEspacioMemoria(int tamanio) { //Cada conexion es efimera
    int conexion = crearConexionMemoria(); // Ya incluyo el hanshake acá
    if (conexion == -1) {
        log_error(logger, "No se pudo conectar a la memoria");
        return false;
    }

    // Le envio la cantidad de memoria que quiero a memoria
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = SOLMEMORIAKERNEL;
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);

    // Espero la respuesta de memoria
    int cod_rta = recibir_operacion(conexion);
    bool memOk = false;
    if (cod_rta != RTAMEMORIAKERNEL) {
        log_error(logger, "No se pudo asignar memoria");
    }
    else {
        t_list* lista = list_create();
        lista = recibir_paquete(conexion);
        int rtaMemoria;
        memcpy(&rtaMemoria, list_get(lista, 0), sizeof(int));
        list_destroy(lista);
        if(rtaMemoria != 1) {
            log_error(logger, "No se pudo asignar memoria, rtaMemoria: %d", rtaMemoria);
        } else {
            memOk = true;
        }
    }
    close(conexion);
    return memOk;
}

int crearConexionMemoria() { // Incluye el handshake
    int conexion = crearConexionCliente(configKernel->ip_memoria, configKernel->puerto_memoria);
    if (conexion == -1) {
        log_error(logger, "No se pudo conectar a la memoria");
        return -1;
    }

    if(client_handshake(conexion)) {
        return conexion;
    }
    else {
        log_error(logger, "Hubo un problema con el handshake");
        close(conexion);
        return -1;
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
    dictionary_destroy_and_destroy_elements(colasDeIO, (void*) queue_destroy_and_destroy_elements); // TODO Revisar
}