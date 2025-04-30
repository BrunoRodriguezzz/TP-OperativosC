#include "ciclo_instruccion.h"

void fetch(int socket_server) {
    int PID = pcb->pid;
    program_counter = pcb->registros->PC++;
    solicitar_instruccion(socket_server, PID, program_counter);
    log_info(logger,"Fetch Instruccion: PID: %d - FETCH -Programn Counter: %d", PID, program_counter);  
}