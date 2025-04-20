#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>

#define HANDSHAKE 1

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

    enviar_mensaje("¡Hola desde CPU!", conexionMemoria);
    enviar_mensaje("¡Hola desde CPU! >:(", conexionKernelDispatch);
    enviar_mensaje("¡Hola desde CPU! :v", conexionKernelInterrupt);
    liberar_conexion(conexionKernelDispatch);
    liberar_conexion(conexionKernelInterrupt);
    terminar_programa(conexionMemoria, logger, config);
    
    return 0;
}

void conectar_con_kernel(char* id_cpu) {
    int conexion_dispatch;
    int conexion_interrupt;

    char* ip_kernel = config_get_string_value(config_cpu, "IP_KERNEL");
    char* puerto_dispatch = config_get_string_value(config_cpu, "PUERTO_KERNEL_DISPATCH");
    char* puerto_interrupt = config_get_string_value(config_cpu, "PUERTO_KERNEL_INTERRUPT");

    // Conexión a Dispatch
    conexion_dispatch = crearConexionCliente(ip_kernel, puerto_dispatch);
    if (conexion_dispatch == -1) {
        log_error(logger, "Fallo al conectar con Kernel (Dispatch)");
        exit(EXIT_FAILURE);
    }

    // Conexión a Interrupt
    conexion_interrupt = crearConexionCliente(ip_kernel, puerto_interrupt);
    if (conexion_interrupt == -1) {
        log_error(logger, "Fallo al conectar con Kernel (Interrupt)");
        exit(EXIT_FAILURE);
    }

    // HANDSHAKE manual con cada socket
    int handshake_code = HANDSHAKE;

    // Primero mando el código de operación
    send(conexion_dispatch, &handshake_code, sizeof(int), 0);

    send(conexion_interrupt, &handshake_code, sizeof(int), 0);

    // Guardar conexiones globales
    socket_dispatch = conexion_dispatch;
    socket_interrupt = conexion_interrupt;

    log_info(logger, "CPU conectada al Kernel (dispatch e interrupt) con handshake exitoso");
}