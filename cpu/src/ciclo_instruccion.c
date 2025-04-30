#include "ciclo_instruccion.h"

void fetch(int conexion_memoria, pcb* pcb){
    int pid = pcb->PID;
    int pc  = pcb->PC;

    pedir_instruccion_memoria(conexion_memoria, pcb); // PEDIMOS LA INSTRUCCION A MEMORIA
    
    t_list* instruccion = recibir_instruccion(conexion_memoria); // RECIBIMOS LA INSTRUCCION DE MEMORIA

    log_info(logger, "Fetch completado: PID %d - PC %d", pcb->PID, pcb->PC);
    pcb->PC += 1; // AUMENTAMOS EL PC DEL PCB

    ejecutar_instruccion(instruccion, pcb); //A HACER (seria la parte de decode-execute)

    list_destroy(instruccion);
}

