#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>

int main() {

    int conexionMemoria;
    int conexionKernelDispatch;
    int conexionKernelInterrupt;
	char* ipMemoria;
	char* puertoMemoria;
    char* ipKernel;
    char* puertoDispatch;
    char* puertoInterrupt;

    logger = log_create("CPU.log", "CPU", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabrita!! :3 >:(");
    
    t_config* config = iniciar_config("cpu.config");
    ipMemoria = config_get_string_value(config, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(config, "PUERTO_MEMORIA");
    ipKernel = config_get_string_value(config, "IP_KERNEL");
    puertoDispatch = config_get_string_value(config, "PUERTO_KERNEL_DISPATCH");
    puertoInterrupt = config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT");

    conexionMemoria = crearConexionCliente(ipMemoria, puertoMemoria);
    conexionKernelDispatch = crearConexionCliente(ipKernel, puertoDispatch);
    conexionKernelInterrupt = crearConexionCliente(ipKernel, puertoInterrupt);

    enviar_identificador_a_kernel("CPU_DISPATCH", conexionKernelDispatch);
    // enviar_identificador_a_kernel("CPU_INTERRUPT", conexionKernelInterrupt);

    int result;

    recv(conexionKernelDispatch, &result, sizeof(int), MSG_WAITALL);
    // recv(conexion_interrupt, &result, sizeof(int), MSG_WAITALL); 

    if(result == 1) {
        log_info(logger, "Handshake con el kernel dispatch OK");
    } else {
        log_error(logger, "Handshake con el kernel dispatch ERROR");
    }

    // enviar_mensaje("¡Hola desde CPU!", conexionMemoria);
    // enviar_mensaje("¡Hola desde CPU! >:(", conexionKernelDispatch);
    // enviar_mensaje("¡Hola desde CPU! :v", conexionKernelInterrupt);
    liberar_conexion(conexionKernelDispatch);
    liberar_conexion(conexionKernelInterrupt);
    terminar_programa(conexionMemoria, logger, config);
    
    return 0;
}

void enviar_identificador_a_kernel(char* id, int socket) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = HANDSHAKE;
    agregar_a_paquete(paquete, id, strlen(id) + 1); // Enviamos el identificador como string
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);

    log_info(logger, "Handshake enviado al Kernel con ID: %s", id);
}
