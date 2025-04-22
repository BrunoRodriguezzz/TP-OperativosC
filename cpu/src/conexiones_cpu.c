#include "conexiones_cpu.h"

int conectar_con_kernel(char* id_cpu) {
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

    int result1;
    int result2;

    recv(conexion_dispatch, &result1, sizeof(int), MSG_WAITALL);
    recv(conexion_interrupt, &result2, sizeof(int), MSG_WAITALL);

    
    if (result1 == 1 && result2 == 1) {
        return 1;
    } else {
        return 0;
    }
    
}

