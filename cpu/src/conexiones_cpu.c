#include <utils/conexiones_cpu.h>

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
    }
    // Conexión a Interrupt
    conexion_interrupt = crearConexionCliente(ip_kernel, puerto_interrupt);
    if (conexion_interrupt == -1) {
        log_error(logger, "Fallo al conectar con Kernel (Interrupt)");
    }
    
    
    //mando el id del cpu mediante un paquete al kernel
    enviar_identificador_a_kernel(id_cpu, conexion_dispatch);
    enviar_identificador_a_kernel(id_cpu, conexion_interrupt);

    int32_t result;

    recv(conexion_dispatch, &result, sizeof(int32_t), MSG_WAITALL);
    recv(conexion_interrupt, &result, sizeof(int32_t), MSG_WAITALL);

    
    if (result == 0) {
        //dps se ve
    } else {
        // nose
    }
    
}

