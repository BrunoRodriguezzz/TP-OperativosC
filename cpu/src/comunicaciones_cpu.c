#include "comunicaciones_cpu.h"

//esto es para el FETCH
// Se encarga de pedir la instrucción a memoria
void pedir_instruccion_memoria(){
    
    log_info(logger, "mando pedido de instruccion");

    log_info(logger, "Conexion actual: %d", conexion_memoria);
    
    int pid = PCB_CPU->PID;
    int pc  = PCB_CPU->PC;

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_INSTRUCCION;
    log_debug(logger, "codigo de operacion actual: %d", paquete->codigo_operacion);

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);
    log_debug(logger, "QUE PAQUETE");
}

//se encarga de recibir la instrucción de memoria
char* recibir_instruccion(){
    
    op_code codigo_operacion = recibir_operacion(conexion_memoria);
    t_list* lista = recibir_paquete(conexion_memoria);
    log_debug(logger, "tamaño lista: %d", list_size(lista));
    log_debug(logger, "primer elemento de la lista: %p", list_get(lista, 1));

    log_debug(logger, "codigo de operacion: %d", codigo_operacion);

    char* instruccion = list_get(lista, 1); // Obtengo la instrucción de la lista
    log_debug(logger, "instruccion en recibir_instruccion: %s", instruccion);

    if (instruccion == NULL) {
        log_error(logger, "Error al recibir instrucción desde Memoria");
        list_destroy(lista);
        return NULL;
    }
    return instruccion; 
}
