#include "conexionesKernel.h"

int server_fd_dispatch;
int server_fd_interrupt;
int server_fd_io;

t_dictionary* conexionesCPUDispatch;
t_dictionary* conexionesCPUInterrupt;
t_dictionary* conexionesIO;

// int server_handshake(int socket_cliente){ // Saque el int id_esperado porque no lo usaba
//     int op_code = recibir_operacion(socket_cliente); 
//     if(op_code != HANDSHAKE){
//         return -1;
//     } // Se fija que el codigo de operación que reciba del cliente sea una petición de handshake
//     int size;
//     void* buf = recibir_buffer(&size, socket_cliente);
//     if(!buf){
//         return -1;
//     } // Chequea que el servidor haya recibido los datos del buffer y que no haya habido un error en el medio

//     int module_id;
//     memcpy(&module_id, buf, sizeof(module_id)); // Me copio el module_id del cliente
//     free(buf);

//     t_paquete* respuesta = crear_paquete(); 
//     respuesta -> codigo_operacion = HANDSHAKE_ACK; 
//     agregar_a_paquete(respuesta, &module_id, sizeof(module_id));
//     enviar_paquete(respuesta, socket_cliente);
//     eliminar_paquete(respuesta); // Creo un paquete para enviarle al cliente confirmando que el handshake está OK

//     return module_id; // Devuelvo el ID del cliente   
// }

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
        log_info(logger, "Se conecto un CPU Dispatch");
        // char* identificador = // Lo recibo de alguna manera con el handshake
        // //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        // dictionary_put(conexionesCPUDispatch, identificador, cliente_fd); // Agrego al diccionario
        // No hago un hilo para el dispatch porque la secuencia es: Enviar Mensaje -> Recibir Respuesta. Esa respuesta se recibira en un hilo.
    }
}

void recibirConexionesInterrupt() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_interrupt); // Bloqueante, por lo que el while no se ejecute todo el tiempo.
        log_info(logger, "Se conecto un CPU Interrupt");
        // char* identificador; // Lo recibo de alguna manera con el handshake
        // //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        // dictionary_put(conexionesCPUInterrupt, identificador, cliente_fd); // Agrego al diccionario
        // No hago un hilo para el interrupt porque no recibo mensajes, solo envio interrupciones.
    }
}

void recibirConexionesIO() {
    while (1) { 
        int cliente_fd = esperarCliente(server_fd_io); // Bloqueante, por lo que el while no se ejecuta todo el tiempo.
        log_info(logger, "Se conecto un IO");
        // char* identificador; // Lo recibo de alguna manera con el handshake
        // //server_handshake(cliente_fd, CPU_DISPATCH); // Recibo el handshake y guardo todo en memoria dinamica TODO
        // dictionary_put(conexionesIO, identificador, cliente_fd); // Agrego al diccionario
        // pthread_t hiloIO;  // No se si va asi.
        // pthread_create(&hiloIO, NULL, (void*) atenderIO, cliente_fd); // Le paso el socket al hilo
        // pthread_detach(hiloIO); // Así no te importa guardar la referencia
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
    int conexion = crearConexionCliente(configKernel->ip_memoria, configKernel->puerto_memoria);
    if (conexion == -1) {
        log_error(logger, "No se pudo conectar a la memoria");
        return false;
    }

    // Hago un handshake con la memoria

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

void cerrarConexionesKernel() { 
    // Cierro los sockets de los servidores
    close(server_fd_dispatch);
    close(server_fd_interrupt);
    close(server_fd_io);

    // Cierro los sockets de los clientes
    // dictionary_destroy_and_destroy_elements(conexionesCPUDispatch, (void*) close);
    // dictionary_destroy_and_destroy_elements(conexionesCPUInterrupt, (void*) close);
    // dictionary_destroy_and_destroy_elements(conexionesIO, (void*) close); // Quizas no haga falta, revisar cuando se trabaje con IO
}