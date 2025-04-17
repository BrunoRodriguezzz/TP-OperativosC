#include "pcb.h"

int GlobalPID = 1; //Inicializo en 1, después cuando incializo otro PCB lo incremento.
t_dictionary* diccionarioTemporizadores; //Tiene que inicializarse en algún main.

pcb* crearPCB(int PC) {
    pcb* nuevoPCB = malloc(sizeof(pcb));

    if(nuevoPCB == NULL) { //Algo salio mal
        return NULL;
    }

    nuevoPCB->PC = PC;
    nuevoPCB->PID = GlobalPID;
    inicializarMetricas(nuevoPCB->metricas);

    //Crear vector de temporizadores
    t_temporal** temporizadores = malloc(sizeof(t_temporal*) * ESTADOS_CANTIDAD); //Genera algo parecido a t_temporal* temporizadores[ESTADOS_CANTIDAD] solo que fuera del stack
    for (int i = 0; i < ESTADOS_CANTIDAD; i++) {
    temporizadores[i] = temporal_create();  // esto no arranca el timer hasta que llames a temporal_restart()
    }


    //Agregar al diccionario
    char* clavePID = string_itoa(GlobalPID);  // Lo convierte a string
    dictionary_put(diccionarioTemporizadores, clavePID, temporizadores);
    GlobalPID += 1;
    free(clavePID);
    return nuevoPCB;
}

void inicializarMetricas(int vector[ESTADOS_CANTIDAD]) {
    for (int i = 0; i < ESTADOS_CANTIDAD; i++)
    {
        vector[i] = 0;
    }
}

void enviarPCB(int conexion, pcb* pcb) {
    t_paquete* nuevoPaquete = crear_paquete();
    nuevoPaquete->codigo_operacion = PCB;
    agregar_a_paquete(nuevoPaquete, &pcb->PID, sizeof(int));
    agregar_a_paquete(nuevoPaquete, &pcb->PC, sizeof(int));
    agregar_a_paquete(nuevoPaquete, pcb->metricas, sizeof(int)*ESTADOS_CANTIDAD);

    enviar_paquete(nuevoPaquete, conexion);
    eliminar_paquete(nuevoPaquete);
}

pcb* recibirPCB(int conexion) {
    t_list* elementosPCB = recibir_paquete(conexion);
    pcb* nuevoPCB = malloc(sizeof(pcb));

    if(nuevoPCB == NULL) { //Algo salio mal
        return NULL;
    } 

    memcpy(&nuevoPCB->PID, list_get(elementosPCB, 0), sizeof(int));
    memcpy(&nuevoPCB->PC, list_get(elementosPCB, 1), sizeof(int));
    memcpy(nuevoPCB->metricas, list_get(elementosPCB, 2), sizeof(int) * ESTADOS_CANTIDAD);
    list_destroy_and_destroy_elements(elementosPCB, free);
    return nuevoPCB;
}

void destruirPCB(pcb* PCB) {
    char* clavePID = string_itoa(PCB->PID);
    eliminarTemporizador(clavePID);
    free(PCB);
    free(clavePID);
}

void eliminarTemporizador(char* id) {
    dictionary_remove_and_destroy(diccionarioTemporizadores, id, destruir_temporizadores);
}

void destruir_temporizadores(void* ptr) {
    t_temporal** temporizadores = (t_temporal**) ptr;
    for (int i = 0; i < ESTADOS_CANTIDAD; i++) {
        temporal_destroy(temporizadores[i]);
    }
    free(temporizadores);
}

void aumentarContadorEnEstado(estado_proceso ESTADO, pcb* pcb) {
    pcb->metricas[ESTADO] += 1;
}