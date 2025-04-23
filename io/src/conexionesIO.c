#include <conexionesIO.h>

int socketKernel;

void iniciar_conexiones_io(char* identidicador) {
    socketKernel = crearConexionCliente(configIO->ipKernel, configIO->puertoKernel);
    if (socketKernel == -1) {
        log_error(logger, "No se pudo conectar al Kernel");
        exit(EXIT_FAILURE);
    }
    int respuesta = realizarHandshake(identidicador);
    if (respuesta == 1) {
        log_info(logger, "Handshake exitoso");
        //recibirPeticiones()
    }
    {
        log_info(logger, "No se pudo realizar el handshake con el Kernel");
        close(socketKernel);
    }
}

int realizarHandshake(char* identificador) {
    // Creo el paquete
    t_paquete* paquete = crearPaquete();
    paquete->codigoOperacion = HANDSHAKE;
    int tamanio = strlen(identificador) + 1;
    agregarApaquete(paquete, identificador, tamanio);
    // Envio el paquete
    enviarPaquete(paquete, socketKernel);
    // Elimino el paquete
    eliminarPaquete(paquete);
    // Espero la respuesta
    int respuesta;
    recv(socketKernel, &respuesta, sizeof(int), MSG_WAITALL);
    // Devuelvo la respuesta 1 bien, -1 mal
    return respuesta;
}
