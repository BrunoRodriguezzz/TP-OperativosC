#include "comunicaciones_cpu.h"

//esto es para el FETCH
// Se encarga de pedir la instrucción a memoria
void pedir_instruccion_memoria(int conexion_memoria){
    int pid = PCB_CPU->PID;
    int pc  = PCB_CPU->PC;

    enviarPCB(conexion_memoria, PCB_CPU);

}

//se encarga de recibir la instrucción de memoria
char* recibir_instruccion(int conexion_memoria){
    
    t_list* lista = recibir_paquete(conexion_memoria);

    char* instruccion = list_get(lista, 0); // Obtengo la instrucción de la lista

    if (instruccion == NULL) {
        log_error(logger, "Error al recibir instrucción desde Memoria");
        list_destroy(lista);
        return NULL;
    }
    return instruccion; 
}

