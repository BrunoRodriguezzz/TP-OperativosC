#include "ciclo_instruccion.h"

void ciclo_instruccion(int conexion_memoria){
    
    log_debug(logger,"Iniciando ciclo de instrucción");
    
    bool continuar_ejecucion = true;

    while(continuar_ejecucion){
    log_info(logger, "--- Ciclo [PC=%d] ---", PCB_CPU->PC);

    //1. FETCH
    t_list* instruccion = fetch(conexion_memoria); 
    if (!instruccion){
        log_info(logger, "No se recibió instrucción válida. Finalizando ciclo de instrucción.");
    } break;
   // [[WRITE], [DIRECCION], [VALOR]] = instruccion pc 1

   // 2. DECODE + EXECUTE
    execute(instruccion); 

    // 3. Verificar si fue EXIT (sin necesidad de recibir confirmación)
    // (Asumiendo que execute() ya envió el paquete al Kernel)
    if (((tipo_opcode)list_get(instruccion, 0)) == opcode_EXIT) {
        continuar_ejecucion = false;
        log_info(logger, "Proceso finalizado por EXIT");
    }

    // 4. Liberar recursos
    list_destroy_and_destroy_elements(instruccion, free);
    }
    
    log_info(logger, "Ciclo de instrucciones finalizado para PID %d", PCB_CPU->PID);
}

t_list* fetch(int conexion_memoria){

    pedir_instruccion_memoria(conexion_memoria); // PEDIMOS LA INSTRUCCION A MEMORIA
    
    t_list* instruccion = recibir_instruccion(conexion_memoria); // RECIBIMOS LA INSTRUCCION DE MEMORIA  [Write, direccion, valor]

    log_info(logger, "Fetch Instrucción: ## PID: %d - FETCH - Program Counter: %d", PCB_CPU->PID, PCB_CPU->PC);

    return instruccion;
}

void execute(t_list* instruccion){ 

    tipo_opcode opcode = (tipo_opcode) list_get(instruccion, 0);

    switch(opcode) {
        case NOOP:
            log_info(logger, "## PID: %d - Ejecutando: NOOP", PCB_CPU->PID);
            ejecutar_noop();
            PCB_CPU->PC++;
            break;
        case WRITE:
            log_info(logger, "## PID: %d - Ejecutando: WRITE - Dirección: %s - Dato: %s", 
                PCB_CPU->PID, (char*) list_get(instruccion, 1), (char*) list_get(instruccion, 2));
            //ejecutar_write(instruccion);
            PCB_CPU->PC++;
            break;
        case READ:
            log_info(logger, "## PID: %d - Ejecutando: READ - Dirección: %s", 
                PCB_CPU->PID, (char*) list_get(instruccion, 1));
            //ejecutar_read(instruccion);
            PCB_CPU->PC++;
            break;
        case GOTO:
            log_info(logger, "## PID: %d - Ejecutando: GOTO - Nuevo PC: %s",
                PCB_CPU->PID, (char*) list_get(instruccion, 1));
            ejecutar_goto(instruccion);  // Cambia el PC dentro de la función
            break;
        case opcode_IO:
            log_info(logger, "## PID: %d - Ejecutando: IO - Dispositivo: %s - Tiempo: %s", 
                PCB_CPU->PID, (char*) list_get(instruccion, 1), (char*) list_get(instruccion, 2));
            ejecutar_io(instruccion);
            PCB_CPU->PC++;
            break;
        case opcode_INIT_PROC:
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - Archivo: %s - Tamaño: %s", 
                PCB_CPU->PID, (char*) list_get(instruccion, 1), (char*) list_get(instruccion, 2));
            ejecutar_init_proc(instruccion);
            PCB_CPU->PC++;
            break;
        case opcode_DUMP_MEMORY:
            log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", PCB_CPU->PID);
            ejecutar_dump_memory(instruccion);
            PCB_CPU->PC++;
            break;
        case opcode_EXIT:
            log_info(logger, "## PID: %d - Ejecutando: EXIT", PCB_CPU->PID);
            ejecutar_exit(instruccion);
            PCB_CPU->PC++;
            break;
        default:
            log_error(logger, "Instrucción desconocida para PID %d", PCB_CPU->PID);
            break;
    }

    list_destroy(instruccion); // Liberar memoria de los parámetros
}

// INSTRUCCIONES :D

void ejecutar_noop(){
    usleep(1000 * 1000);  // 1 segundo = 1000000 microsegundos
}

void ejecutar_goto(t_list* instruccion) {
    if (list_size(instruccion) < 2) {
        log_error(logger, "GOTO: Falta el parámetro de dirección");
        return;
    }

    char* direccion_str = (char*) list_get(instruccion, 1);
    int nueva_direccion = atoi(direccion_str);

    PCB_CPU->PC = nueva_direccion;

    log_info(logger, "GOTO - PID %d - Nuevo PC: %d", PCB_CPU->PID, nueva_direccion);
}


//SYSCALLS

void ejecutar_io(t_list* instruccion){
    // 1) Validar que tenga al menos 3 elementos: ["IO", dispositivo, tiempo]
    if (list_size(instruccion) < 3) {
        log_error(logger, "IO: faltan parámetros (dispositivo y tiempo)");
        return;
    }

    // 2) Extraer parámetros
    char* dispositivo = (char*) list_get(instruccion, 1);
    int tiempo = atoi((char*) list_get(instruccion, 2));

    // 3) Log de la syscall
    log_info(logger, "## PID: %d - Syscall IO - Dispositivo: %s - Tiempo: %d ms",
        PCB_CPU->PID, dispositivo, tiempo);


    enviar_instruccion_io_a_kernel(dispositivo, tiempo); // Enviar la instrucción al Kernel
}

void enviar_instruccion_io_a_kernel(char* dispositivo, int tiempo){
    // 4) Armar y enviar el paquete al Kernel
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = IO;  // el opcode definido para la syscall IO

    // Agregamos el dispositivo (cadena con '\0')
    agregar_a_paquete(paquete, dispositivo, strlen(dispositivo) + 1);

    // Agregamos el tiempo (int)
    agregar_a_paquete(paquete, &tiempo, sizeof(int));

    enviar_paquete(paquete, conexion_kernel_dispatch); //GLOBAL (esta en conexiones)
    eliminar_paquete(paquete);
}

void ejecutar_init_proc(t_list* instruccion) {
    // 1) Validar que tenga al menos 3 elementos: ["INIT_PROC", archivo, tamaño]
    if (list_size(instruccion) < 3) {
        log_error(logger, "INIT_PROC: faltan parámetros (archivo y tamaño)");
        return;
    }

    // 2) Extraer parámetros
    char* archivo = (char*) list_get(instruccion, 1);
    int tamanio = atoi((char*) list_get(instruccion, 2));

    // 3) Log de la syscall
    log_info(logger, "## PID: %d - Syscall INIT_PROC - Archivo: %s - Tamaño: %d",
        PCB_CPU->PID, archivo, tamanio);

    // 4) Enviar la instrucción al Kernel
    enviar_instruccion_init_proc_a_kernel(archivo, tamanio);
}

void enviar_instruccion_init_proc_a_kernel(char* archivo, int tamanio){

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INIT_PROC;  // Asegurate de tener este código definido

    // Agregar archivo como string (incluyendo '\0')
    agregar_a_paquete(paquete, archivo, strlen(archivo) + 1);

    // Agregar tamaño como entero
    agregar_a_paquete(paquete, &tamanio, sizeof(int));

    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);
}

void ejecutar_dump_memory(t_list* instruccion) {

    log_info(logger, "## PID: %d - Syscall DUMP_MEMORY", PCB_CPU->PID);
    enviar_instruccion_dump_memory_a_kernel();
}

void enviar_instruccion_dump_memory_a_kernel() {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = DUMP_MEMORY;  // Definilo en tu enum de opcodes

    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);
}

void ejecutar_exit(t_list* instruccion) {
    log_info(logger, "## PID: %d - Syscall EXIT", PCB_CPU->PID);
    enviar_instruccion_exit_a_kernel();
}

void enviar_instruccion_exit_a_kernel() {

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = EXIT;  // Asegurate que esté en tu enum

    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);
}
