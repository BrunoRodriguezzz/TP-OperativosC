#include "instrucciones_cpu.h"

void pedir_instruccion_memoria(conexion_memoria, pcb_resultado){
    int pid = pcb_resultado->PID;
    int pc = pcb_resultado->PC;

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = PEDIDO_INSTRUCCION;

    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, conexion_memoria);
    eliminar_paquete(paquete);

    t_list* parametros = recibir_paquete(conexion_memoria);

    char* instruccion_str = string_new(); // inicializa la cadena de instrucción
    for (int i = 0; i < list_size(parametros); i++) { 
        char* param = list_get(parametros, i); // obtiene el parámetro de la lista
        string_append(&instruccion_str, param); // agrega el parámetro a la cadena de instrucción
        if (i < list_size(parametros) - 1) // si no es el último parámetro agrega un espacio
            string_append(&instruccion_str, " ");
    }

    log_info(logger, "CPU recibió instrucción: %s", instruccion_str);
    free(instruccion_str);

    iniciar_ciclo_de_ejecucion(parametros, pcb_resultado); // ejecuta la instrucción con los parámetros recibidos FALTA HACER!!!!!!!

    list_destroy(parametros);
}

