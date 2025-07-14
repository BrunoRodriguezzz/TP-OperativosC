#include "ciclo_instruccion.h"

void ciclo_instruccion(){
    log_debug(logger,"Iniciando ciclo de instrucción");
    bool continuar_ejecucion = true;
    pthread_mutex_lock(&mutex_pcb);
    int pid_aux = PCB_CPU->PID;
    pthread_mutex_unlock(&mutex_pcb);

    while(continuar_ejecucion){
        //1. FETCH
        char* instruccion_raw = fetch();
        
        if (!instruccion_raw){
            log_info(logger, "No se recibió instrucción válida. Finalizando ciclo de instrucción.");
            break;
        } 

        //2.DECODE
        t_instruccion* instruccion = decode(instruccion_raw);
        free(instruccion_raw);

        //3.EXECUTE
        pthread_mutex_lock(&mutex_pcb);
        execute(instruccion); 
        pthread_mutex_unlock(&mutex_pcb);
        
        if (esBloquente(instruccion)) {
            continuar_ejecucion = false;
            log_debug(logger, "Proceso finalizado/bloqueado por %d", instruccion->opcode);
            pthread_mutex_lock(&mutex_pcb);
            limpiar_proceso_actual();
            pthread_mutex_unlock(&mutex_pcb);
            break;
        }

        //4. verifica si hay interrupciones
        if(atomic_load(&interrupt_flag)){
            pthread_mutex_lock(&mutex_pcb);
            if (PCB_CPU == NULL) {
                pthread_mutex_unlock(&mutex_pcb);
                log_error(logger, "No hay proceso cargado al momento de la interrupción");
            } else {
                log_info(logger, "## PID: %d - Proceso interrumpido. Devuelto al Kernel", PCB_CPU->PID);
                devolver_proceso_a_kernel(); // le paso a kernel el PCB
                limpiar_proceso_actual();
                pthread_mutex_unlock(&mutex_pcb);
            }
            atomic_store(&interrupt_flag, 0); // reseteo la flag de interrupción
            continuar_ejecucion = false;
        }
        destruir_instruccion(instruccion);
    }

    log_info(logger, "Ciclo de instrucciones finalizado para PID %d", pid_aux);
    sem_post(&sem_ciclo_terminado);
}

void limpiar_proceso_actual() {
    if (PCB_CPU != NULL) {
        eliminar_tlb_de_pid(PCB_CPU->PID);
        escribir_en_memoria_paginas_modificadas_de_cache(PCB_CPU->PID); // Toma todas las páginas que el proceso pid haya modificado en la caché y las escribe en memoria principal.
        free(PCB_CPU);
        PCB_CPU = NULL;
    }
}

void escribir_en_memoria_paginas_modificadas_de_cache(int pid) {
    int cantidad;
    pagina_modificada* modificadas = extraer_paginas_modificadas(pid, &cantidad);

    for (int i = 0; i < cantidad; i++) {
        int direccion_logica = modificadas[i].pagina * TAM_PAGINA;
        int direccion_fisica = traducir_a_fisica(direccion_logica);
        escribir_en_memoria(pid, direccion_fisica, modificadas[i].contenido, strlen(modificadas[i].contenido) + 1);
        free(modificadas[i].contenido);
    }

    free(modificadas);
}

char* fetch(){

    pedir_instruccion_memoria(); // PEDIMOS LA INSTRUCCION A MEMORIA

    if (atomic_load(&interrupt_flag)) {
        log_debug(logger, "Interrupción detectada antes de recibir instrucción");
        return NULL;
    }
    
    char* instruccion = recibir_instruccion(); // RECIBIMOS LA INSTRUCCION DE MEMORIA  [Write direccion valor]

    pthread_mutex_lock(&mutex_pcb);
    log_info(logger, "Fetch Instrucción: ## PID: %d - FETCH - Program Counter: %d", PCB_CPU->PID, PCB_CPU->PC);
    pthread_mutex_unlock(&mutex_pcb);

    return instruccion; 
}

t_instruccion* decode(char* instruccion_raw){
    char** partes = string_split(instruccion_raw, " "); //separo por espacios

    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    instruccion->opcode = obtener_opcode(partes[0]);
    instruccion->requiere_traduccion = requiere_traduccion(instruccion->opcode);

    //cuento los parametros
    int i = 0;
    while(partes[i+1] != NULL) i++;

    instruccion->parametros = malloc(sizeof(char*) * (i + 1)); // +1 para el ultimo parametro "NULL"

    for(int j = 0; j < i; j++){
        instruccion->parametros[j] = strdup(partes[j+1]);
    }
    instruccion->parametros[i] = NULL;

    instruccion->num_parametros = i;

    string_array_destroy(partes);
    return instruccion;
}

bool requiere_traduccion(tipo_opcode opcode) { // GOTO en realidad no requiere traduccion porque no hace acceso a memoria
    return opcode == WRITE || opcode == READ;
}

tipo_opcode obtener_opcode(char* nombre){
    if(strcmp(nombre, "NOOP") == 0) return NOOP;
    if(strcmp(nombre, "WRITE") == 0) return WRITE;
    if(strcmp(nombre, "READ") == 0) return READ;
    if(strcmp(nombre, "GOTO") == 0) return GOTO;
    if(strcmp(nombre, "IO") == 0) return opcode_IO;
    if(strcmp(nombre, "INIT_PROC") == 0) return opcode_INIT_PROC;
    if(strcmp(nombre, "DUMP_MEMORY") == 0) return opcode_DUMP_MEMORY;
    if(strcmp(nombre, "EXIT") == 0) return opcode_EXIT;
    return -1;
}

void execute(t_instruccion* instruccion){ 

    tipo_opcode opcode = instruccion->opcode;
    char** params = instruccion->parametros;
    //int evita_incrementar_pc = 0;

    switch(opcode) {
        case NOOP:
            log_info(logger, "## PID: %d - Ejecutando: NOOP", PCB_CPU->PID);
            PCB_CPU->PC = PCB_CPU->PC + 1;
            ejecutar_noop();
            break;
        case WRITE:
            log_info(logger, "## PID: %d - Ejecutando: WRITE - Dirección: %s - Dato: %s", 
                PCB_CPU->PID, params[0], params[1]);
                PCB_CPU->PC = PCB_CPU->PC + 1;
                ejecutar_write(instruccion); // TODO: hay validaciones repetidas, se podria haer una funcion validacion para no ir repitiendo --> bool validar_parametros(char** params, int esperados, char* nombre_instr);
            break;
        case READ:
            log_info(logger, "## PID: %d - Ejecutando: READ - Dirección: %s", 
                PCB_CPU->PID, params[0]);
                PCB_CPU->PC = PCB_CPU->PC + 1;
                ejecutar_read(instruccion);
            break;
        case GOTO:
            log_info(logger, "## PID: %d - Ejecutando: GOTO - Nuevo PC: %s",
                PCB_CPU->PID, params[0]);
                ejecutar_goto(instruccion);  // Cambia el PC dentro de la función
            break;
        case opcode_IO:
            log_info(logger, "## PID: %d - Ejecutando: IO - Dispositivo: %s - Tiempo: %s", 
                PCB_CPU->PID, params[0], params[1]);
                PCB_CPU->PC = PCB_CPU->PC + 1;
                ejecutar_io(instruccion);
            break; 
        case opcode_INIT_PROC:
            log_info(logger, "## PID: %d - Ejecutando: INIT_PROC - Archivo: %s - Tamaño: %s", 
                PCB_CPU->PID, params[0], params[1]);
                PCB_CPU->PC = PCB_CPU->PC + 1;
                ejecutar_init_proc(instruccion);
            break; 
        case opcode_DUMP_MEMORY:
            log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY", PCB_CPU->PID);
            PCB_CPU->PC = PCB_CPU->PC + 1;
            ejecutar_dump_memory(instruccion);
            break; 
        case opcode_EXIT:
            log_info(logger, "## PID: %d - Ejecutando: EXIT", PCB_CPU->PID);
            PCB_CPU->PC = PCB_CPU->PC + 1;
            ejecutar_exit(instruccion);
            break; 
        default:
            log_error(logger, "Instrucción desconocida para PID %d", PCB_CPU->PID);
            break;
    }

    // if (!evita_incrementar_pc) {
    //     PCB_CPU->PC+1;
    // }
}

bool esBloquente(t_instruccion* instruccion){
    switch (instruccion->opcode){
        case opcode_IO:
        case opcode_DUMP_MEMORY:
        case opcode_EXIT:
            return true;
        default:
            return false;
    }
}

// INSTRUCCIONES :D

void ejecutar_noop(){
    usleep(1000 * 1000);  // 1 segundo = 1000000 microsegundos
}

void ejecutar_goto(t_instruccion* instruccion) {
    char** params = instruccion->parametros;
    
    if (instruccion->num_parametros < 1) {
        log_error(logger, "GOTO: Falta el parámetro de dirección");
        return; // TODO: no se si estaria bien devolver 1
    }

    int nueva_direccion = atoi(params[0]);
    PCB_CPU->PC = nueva_direccion;

}

void ejecutar_write(t_instruccion* instruccion){
    log_debug(logger, "ejecutar_write");
    char** params = instruccion->parametros;

    if (instruccion->num_parametros < 2) { // estaba esto --> params[0] == NULL || params[1] == NULL  ||||||  creo q con este nuevo parametro que agregue (num_parametros) nos podemos ahorrar muchos condicionales largos
        log_error(logger, "WRITE: Faltan parámetros (dirección y datos)");
        return;
    }

    int dir_logica = atoi(params[0]);
    char* dato = params[1];
    
    int dir_fisica = traducir_a_fisica(dir_logica);

    if (dir_fisica == -1) {
        log_error(logger, "WRITE: Error al traducir dirección lógica %u para PID %d", dir_logica, PCB_CPU->PID);
        return;
    }

    int pagina = dir_logica / TAM_PAGINA;
    escribir_en_cache(PCB_CPU->PID, pagina, dato);  // escritura en caché

    log_info(logger, "PID: %d - Acción: WRITE - Dirección física: %u - Valor: %s", PCB_CPU->PID, dir_fisica, dato);

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_WRITE_MEMORIA;
    log_debug(logger, "Enviando WRITE a memoria para PID %d", PCB_CPU->PID);

    int tamanio = strlen(dato) + 1;
    //le enviamos los datos del write a memoria
    agregar_a_paquete(paquete, &PCB_CPU->PID, sizeof(int));
    agregar_a_paquete(paquete, &dir_fisica, sizeof(int));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    agregar_a_paquete(paquete, dato, strlen(dato) + 1);
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    int res;
    recv(conexion_memoria, &res, sizeof(int), MSG_WAITALL);
    if(res == 1){
        log_debug(logger, "Escritura exitosa en memoria para PID %d", PCB_CPU->PID);
    }
}

void ejecutar_read(t_instruccion* instruccion) {
    char** params = instruccion->parametros;

    if (instruccion->num_parametros < 2) {
        log_error(logger, "READ: Faltan parámetros (dirección y tamaño)");
        return;
    }

    int dir_logica = atoi(params[0]); 
    int tamanio = atoi(params[1]);

    int dir_fisica = traducir_a_fisica(dir_logica);

    if (dir_fisica == -1) {
        log_error(logger, "READ: Error al traducir dirección lógica %u para PID %d", dir_logica, PCB_CPU->PID);
        return; // TODO: no se si estaria bien devolver 1 
    }

    int pagina = dir_logica / TAM_PAGINA;
    char* datos = leer_de_cache(PCB_CPU->PID, pagina);

    if (datos == NULL) {
        datos = leer_de_memoria(PCB_CPU->PID, dir_fisica, tamanio);
        escribir_en_cache(PCB_CPU->PID, pagina, datos);  // cargar en cache después del MISS
    }

    log_info(logger, "PID: %d - Acción: READ - Dirección física: %u - Valor: %s", PCB_CPU->PID, dir_fisica, datos);

    free(datos);
}


 void ejecutar_io(t_instruccion* instruccion) {
     if (instruccion->num_parametros < 2) {
        log_error(logger, "IO: faltan parámetros (dispositivo y tiempo)");
        return;
     }
     char* dispositivo = instruccion->parametros[0];
     int   tiempo      = atoi(instruccion->parametros[1]);

    enviar_instruccion_io_a_kernel(dispositivo, tiempo);

     log_debug(logger, "Kernel liberó Proceso tras IO %s/%dms", dispositivo, tiempo);
 }

int enviar_instruccion_io_a_kernel(char* dispositivo, int tiempo) {
    // // 1) Aviso al Kernel de la syscall por dispatch:
    // enviar_operacion(conexion_kernel_dispatch, IO);
    // 2) Empaqueto los argumentos y envío:

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = IO;
    agregar_a_paquete(paquete, dispositivo, strlen(dispositivo) + 1);
    agregar_a_paquete(paquete, &tiempo, sizeof(int));
    agregar_a_paquete(paquete, &PCB_CPU->PC, sizeof(int)); // Agregar PC actual
    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);

    // 3) Espero la confirmación por el canal de interrupciones:
    // int32_t pid_net;
    // recv(conexion_kernel_interrupt, &pid_net, sizeof(pid_net), MSG_WAITALL);
    
    // int pid_terminado = ntohl(pid_net);
    // return pid_terminado;
    return 1;
}


void ejecutar_init_proc(t_instruccion* instruccion){
    char** params = instruccion->parametros;
    // 1) Validar que tenga al menos 3 elementos: ["INIT_PROC", archivo, tamaño]
    if (instruccion->num_parametros < 2) {
        log_error(logger, "INIT_PROC: faltan parámetros (archivo y tamaño)");
        return; // TODO: no se si estaria bien devolver 1
    }

    // 2) Extraer parámetros
    char* archivo = params[0];
    int tamanio = atoi(params[1]);

    enviar_instruccion_init_proc_a_kernel(archivo, tamanio);
}

void enviar_instruccion_init_proc_a_kernel(char* archivo, int tamanio){

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INIT_PROC; 

    // Agregar archivo como string (incluyendo '\0')
    agregar_a_paquete(paquete, archivo, strlen(archivo) + 1);

    // Agregar tamaño como entero
    agregar_a_paquete(paquete, &tamanio, sizeof(int));

    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);
}

void ejecutar_dump_memory(t_instruccion* instruccion){
    enviar_instruccion_dump_memory_a_kernel();
}

void enviar_instruccion_dump_memory_a_kernel() {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = DUMP_MEMORY;
    agregar_a_paquete(paquete, &PCB_CPU->PID, sizeof(int));
    agregar_a_paquete(paquete, &PCB_CPU->PC, sizeof(int)); // Agregar PC actual
    log_debug(logger, "Enviando DUMP_MEMORY para PID: %d, PC: %d", PCB_CPU->PID, PCB_CPU->PC);
    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);
}

void ejecutar_exit(t_instruccion* instruccion) {
    enviar_instruccion_exit_a_kernel();
}

void enviar_instruccion_exit_a_kernel() {

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = EXIT; 

    enviar_paquete(paquete, conexion_kernel_dispatch);
    eliminar_paquete(paquete);
}

void devolver_proceso_a_kernel(){

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INTERRUPCION;

    // Agregamos PID y PC actualizados
    agregar_a_paquete(paquete, &(PCB_CPU->PID), sizeof(int));
    agregar_a_paquete(paquete, &(PCB_CPU->PC), sizeof(int));

    enviar_paquete(paquete, conexion_kernel_interrupt);
    eliminar_paquete(paquete);
}

void escribir_en_memoria(int pid, int dir_fisica, char* dato, int tam){
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_WRITE_MEMORIA;

    agregar_a_paquete(paquete,&pid, sizeof(int));
    agregar_a_paquete(paquete, &dir_fisica, sizeof(int));
    agregar_a_paquete(paquete, &tam, sizeof(int));
    agregar_a_paquete(paquete, dato, strlen(dato) + 1);

    log_debug(logger, "escribir_en_memoria → PID: %d - Dirección: %d - Dato: '%s' (tamaño: %d)", pid, dir_fisica, dato, tam);
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    //op_code respuesta = recibir_operacion(conexion_memoria);
    int respuesta = 0;
    recv(conexion_memoria, &respuesta, sizeof(int), MSG_WAITALL);

    if (respuesta != 1) {
        log_error(logger, "Error al escribir en memoria para PID %d", pid);
    } else {
        log_info(logger, "PID: %d - Escritura confirmada en Memoria", pid);
    }

}

char* leer_de_memoria(int pid, int direccion_fisica, int tamanio) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OP_READ_MEMORIA;

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &direccion_fisica, sizeof(int));
    agregar_a_paquete(paquete, &tamanio, sizeof(int));

    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    op_code respuesta = recibir_operacion(conexion_memoria);
    if (respuesta != OP_RTA_READ) {
        log_error(logger, "Error al leer memoria física en PID %d", pid);
        return NULL;
    }

    t_list* rta = recibir_paquete(conexion_memoria);
    
    char* datos = list_get(rta, 0);
    list_destroy(rta);
    // int size;
    // void* buffer = recibir_buffer(&size, conexion_memoria);

    // char* datos = malloc(size);
    // memcpy(datos, buffer, size);
    // eliminar_buffer(buffer);

    log_debug(logger, "leer_de_memoria → PID: %d - Dirección: %d - Recibido: '%s'", pid, direccion_fisica, datos ? datos : "(null)");

    return datos;
}

void destruir_instruccion(t_instruccion* instruccion) {
    if (instruccion == NULL) {
        return;
    }

    if (instruccion->parametros != NULL) {
        for (int i = 0; instruccion->parametros[i] != NULL; i++) {
            free(instruccion->parametros[i]);
        }
        free(instruccion->parametros);
    }

    free(instruccion);
}
