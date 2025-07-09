#include "comunicaciones_cpu.h"

//esto es para el FETCH
// Se encarga de pedir la instrucción a memoria
void pedir_instruccion_memoria(){
    
    int pid = PCB_CPU->PID;
    int pc  = PCB_CPU->PC;

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_INSTRUCCION;

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);
}

//se encarga de recibir la instrucción de memoria
char* recibir_instruccion(){
    
    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    if (codigo_operacion != PEDIDO_INSTRUCCION) {
        log_error(logger, "Error al recibir instrucción de Memoria");
        return NULL;
    }
    t_list* lista = recibir_paquete(conexion_memoria);

    char* instruccion = list_get(lista, 1); // Obtengo la instrucción de la lista

    if (instruccion == NULL) {
        log_error(logger, "Error al recibir instrucción desde Memoria");
        list_destroy(lista);
        return NULL;
    }
    return instruccion; 
}
