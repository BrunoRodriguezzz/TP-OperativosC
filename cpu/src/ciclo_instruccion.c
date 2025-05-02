#include "ciclo_instruccion.h"

void ciclo_instruccion(int conexion_memoria){

    t_list* instruccion = fetch(conexion_memoria); // HACEMOS EL FETCH DE LA INSTRUCCION

   // [[WRITE], [DIRECCION], [VALOR]] = instruccion pc 1
    
    ejecutar_instruccion(instruccion); //A HACER (seria la parte de decode-execute)

    PCB->PC += 1; // AUMENTAMOS EL PC DEL PCB

    list_destroy(instruccion);
}

t_list* fetch(int conexion_memoria){

    pedir_instruccion_memoria(conexion_memoria); // PEDIMOS LA INSTRUCCION A MEMORIA
    
    t_list* instruccion = recibir_instruccion(conexion_memoria); // RECIBIMOS LA INSTRUCCION DE MEMORIA  [Write, direccion, valor]

    log_info(logger, "Fetch completado: PID %d - PC %d", PCB->PID, PCB->PC);

    return instruccion;
}

void ejecutar_instruccion(t_list* instruccion){ 
    t_tipo_instruccion tipo_instruccion;   // HACER un struct que contenga el tipo de instruccion y los parametros

    tipo_instruccion = parsearListaDeInstruccion(instruccion);

    switch(tipo_instruccion){
        case NOOP:
            log_info(logger, "Ejecutando instrucción NOOP");
            // ejecutar_noop(instruccion);
            break;
        case WRITE:
            log_info(logger, "Ejecutando instrucción WRITE");
            // ejecutar_write(instruccion);
            break;
        case READ:
            log_info(logger, "Ejecutando instrucción READ");
            // ejecutar_read(instruccion);
            break;
        case GOTO:
            log_info(logger, "Ejecutando instrucción GOTO");
            // ejecutar_goto(instruccion);
            break;
        case IO:
            log_info(logger, "Ejecutando IO");
            // ejecutar_io(instruccion);
            break;
        case INIT_PROC:
            log_info(logger, "Ejecutando INIT_PROC");
            // ejecutar_init_proc(instruccion);
            break;
        case DUMP_MEMORY:
            log_info(logger, "Ejecutando DUMP_MEMORY");
            // ejecutar_dump_memory(instruccion);
            break;
        case EXIT:
            log_info(logger, "Ejecutando EXIT");
            // ejecutar_exit(instruccion);
            break;
        default:
            log_error(logger, "Instrucción desconocida");   
            // Manejar error
            break;
    }

    list_destroy(tipo_instruccion.parametros); // Liberar memoria de los parámetros
}

t_tipo_instruccion* parsearListaDeInstruccion(t_list* instruccion){
    t_tipo_instruccion* resultado;

    char* tipo = list_get(instruccion, 0); // Obtenemos el primer elemento de la lista
        // [WRITE, AX, 10] -> tipo = WRITE
    
    if (strcmpi(tipo, "NOOP"))
        resultado->opcode = NOOP;
    else if (strcmpi(tipo, "WRITE"))
        resultado->opcode = WRITE;
    else if (strcmpi(tipo, "READ"))
        resultado->opcode = READ;
    else if (strcmpi(tipo, "GOTO"))
        resultado->opcode = GOTO;
    else if (strcmpi(tipo, "IO"))
        resultado->opcode = IO;
    else if (strcmpi(tipo, "INIT_PROC"))
        resultado->opcode = INIT_PROC;
    else if (strcmpi(tipo, "DUMP_MEMORY"))
        resultado->opcode = DUMP_MEMORY;
    else if (strcmpi(tipo, "EXIT"))
        resultado->opcode = EXIT;
    else {
        log_error(logger, "Instrucción desconocida: %s", tipo);
        resultado->opcode = -1;
    }

    // Obtener los parámetros (todo menos el primero)
    for (int i = 0; i < list_size(instruccion)-1; i++) {
        resultado->parametros[i] = list_get(instruccion, i+1);
    }

    return resultado;

}