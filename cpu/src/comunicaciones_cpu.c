include "comunicaciones.h"

//esto es para el FETCH
// Se encarga de pedir la instrucción a memoria
void pedir_instruccion_memoria(int conexion_memoria, pcb* pcb_resultado){
    int pid = pcb_resultado->PID;
    int pc = pcb_resultado->PC;

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_INSTRUCCION;

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);
}
//se encarga de recibir la instrucción de memoria
t_list* recibir_instruccion(int conexion_memoria){
    t_list* parametros_instruccion = recibir_paquete(conexion_memoria); // RECIBIMOS EL PAQUETE

    if (parametros_instruccion == NULL) {
        log_error(logger, "Error al recibir instrucción desde Memoria");
        return NULL;
    }

    log_info(logger, "Instrucción recibida desde Memoria (cant. parámetros: %d)", list_size(parametros_instruccion)); 
    return parametros_instruccion; //lista de instrucciones 
}
