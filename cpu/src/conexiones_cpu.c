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