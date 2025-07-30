#include "mmu.h"

int traducir_a_fisica(int direccion_logica) {
    pthread_mutex_lock(&mutex_mmu);
    int pid = PCB_CPU->PID;
    pthread_mutex_unlock(&mutex_mmu);

    int nro_pagina = direccion_logica / TAM_PAGINA; // elimino el desplazamiento de la direccion lógica

    int desplazamiento = direccion_logica % TAM_PAGINA;

    // Buscar en la TLB
    int marco_tlb = buscar_en_tlb(pid, nro_pagina);
    if (marco_tlb != -1) { // Si encuentra el marco (TLB HIT), evito hacer toda la paginación jerárquica. Si no lo encuentra (TLB MISS), busco en las tablas de páginas
        log_info(logger, "TLB HIT para PID %d, página %d → marco %d", pid, nro_pagina, marco_tlb);
        return marco_tlb * TAM_PAGINA + desplazamiento;
    }

    log_info(logger, "TLB MISS para PID %d, página %d", pid, nro_pagina);

    // Si no está en la TLB, procedo a buscar en las tablas de páginas

    int cant_entradas_tabla = CANT_ENTRADAS_TABLA; //obtener_cantidad_entradas_tabla(pid); // TODO: pensar en paginacion jerárquica


    // Calculo la entrada del último nivel
    int* entradas = malloc(sizeof(int) * cantidad_niveles);
    for (int nivel = 0; nivel < cantidad_niveles; nivel++) {
        int divisor = (int)pow(cant_entradas_tabla, cantidad_niveles - nivel - 1);
        entradas[nivel] = (nro_pagina / divisor) % cant_entradas_tabla;
    }
    

    int marco_final = pedir_frame_a_memoria(pid, entradas);
    log_info(logger, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", pid, nro_pagina, marco_final);

    free(entradas);

    if (marco_final == -1) {
        log_error(logger, "Error al obtener dirección física para PID %d", pid);
        return -1;
    }

    agregar_a_tlb(pid, nro_pagina, marco_final); // Después de hacer toda la traducción jerárquica, lo guardo el marco en la TLB para que despues no tenga que acceder a memoria otra vez

    return marco_final * TAM_PAGINA + desplazamiento;
}

int pedir_frame_a_memoria(int pid, int* entradas) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_PEDIR_FRAME_FINAL;

    agregar_a_paquete(paquete, &pid, sizeof(int));

    for(int nivel = 0; nivel < cantidad_niveles; nivel++) {
        int entrada_temp = entradas[nivel];
        agregar_a_paquete(paquete, &entrada_temp, sizeof(int));
    }

    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    if (codigo_operacion != OP_RESPUESTA_FRAME) {
        log_error(logger, "Operacion inesperada al pedir marco final, codigo: %d", codigo_operacion);
        return -1;
    }

    t_list* respuesta = recibir_paquete(conexion_memoria);
    if (respuesta == NULL || list_size(respuesta) < 1) {
        log_error(logger, "Respuesta inválida al pedir frame final");
        return -1;
    }

    int* frame_ptr = list_get(respuesta, 0);
    if (frame_ptr == NULL) {
        log_error(logger, "El valor del frame es NULL");
        list_destroy_and_destroy_elements(respuesta, free);
        return -1;
    }

    int frame = *frame_ptr;
    list_destroy_and_destroy_elements(respuesta, free);

    return frame;
}


int obtener_tabla_nivel_1(int pid) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_PEDIR_TABLA_NIVEL_1; // TODO: agregar el op_code

    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);
    
    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    if (codigo_operacion != OP_RESPUESTA_TABLA_NIVEL_1) { // TODO: no tengo idea cual es el codigo de operacion de esta respuesta
        log_error(logger, "Operacion inesperada al pedir tabla de nivel 1");
        return -1;
    }
    
    int size;
    void* buffer = recibir_buffer(&size, conexion_memoria);

    int tabla_nivel_1;
    memcpy(&tabla_nivel_1, buffer, sizeof(int));
    eliminar_buffer(buffer);

    return tabla_nivel_1;
}

int obtener_tabla_siguiente(int tabla_actual, int entrada) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_PEDIR_TABLA_SIGUIENTE; // TODO: agregar el op_code
    
    agregar_a_paquete(paquete, &tabla_actual, sizeof(int));
    agregar_a_paquete(paquete, &entrada, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    if (codigo_operacion != OP_RESPUESTA_TABLA_SIGUIENTE) {
        log_error(logger, "Operacion inesperada al pedir tabla siguiente");
        return -1;
    }

    int size;
    void* stream = recibir_buffer(&size, conexion_memoria);

    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = size;
    buffer->stream = stream;


    int siguiente_tabla;
    memcpy(&siguiente_tabla, buffer->stream, sizeof(int));
    eliminar_buffer(buffer);

    return siguiente_tabla;
}

int obtener_direccion_fisica(int tabla_final, int entrada, int conexion_memoria) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_PEDIR_FRAME; // Pienso que se podria usar el mismo op_code

    agregar_a_paquete(paquete, &tabla_final, sizeof(int));
    agregar_a_paquete(paquete, &entrada, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    if (codigo_operacion != OP_PEDIR_FRAME) {
        log_error(logger, "Operacion inesperada al pedir marco");
        return -1;
    }

    int size;
    void* buffer = recibir_buffer(&size, conexion_memoria);

    int frame;
    memcpy(&frame, buffer, sizeof(int));
    eliminar_buffer(buffer);

    return frame * TAM_PAGINA;  // Multiplicás por tamaño de página para obtener base física
}