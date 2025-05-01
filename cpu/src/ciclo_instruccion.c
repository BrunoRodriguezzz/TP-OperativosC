#include "ciclo_instruccion.h"

void ciclo_instruccion(int conexion_memoria){
    int pid = PCB->PID;
    int pc  = PCB->PC;

    t_list* instruccion = fetch(conexion_memoria); // HACEMOS EL FETCH DE LA INSTRUCCION

   // [[WRITE], [DIRECCION], [VALOR]] = instruccion pc 1

    decode(instruccion); // HACEMOS EL DECODE DE LA INSTRUCCION
    
    ejecutar_instruccion(instruccion); //A HACER (seria la parte de decode-execute)

    PCB->PC += 1; // AUMENTAMOS EL PC DEL PCB

    list_destroy(instruccion);
}

t_list* fetch(int conexion_memoria){
    int pid = PCB->PID;
    int pc  = PCB->PC;

    pedir_instruccion_memoria(conexion_memoria, PCB); // PEDIMOS LA INSTRUCCION A MEMORIA
    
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
        default:
            log_error(logger, "Instrucción desconocida");
            break;
    }
}