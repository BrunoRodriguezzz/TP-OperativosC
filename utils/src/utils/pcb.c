#include "pcb.h"

int GlobalPID = 1; //Inicializo en 1, después cuando incializo otro PCB lo incremento.
t_dictionary* diccionarioTemporizadores; //Tiene que inicializarse en algún main.
pthread_mutex_t mutexPID = PTHREAD_MUTEX_INITIALIZER;

pcb* crearPCB() {
    pcb* nuevoPCB = malloc(sizeof(pcb));

    if(nuevoPCB == NULL) { //Algo salio mal
        return NULL;
    }
    //Crear temporizador
    t_temporal* temporizador = malloc(sizeof(t_temporal*));

    // Sección crítica: Acceso al PID Global y al Diccionario global
    pthread_mutex_lock(&mutexPID);
    int PID = GlobalPID;
    GlobalPID += 1;
    //Agregar al diccionario
    char* clavePID = string_itoa(PID);  // Lo convierte a string
    dictionary_put(diccionarioTemporizadores, clavePID, temporizador);
    pthread_mutex_unlock(&mutexPID);

    nuevoPCB->PC = 0; // Este valor lo maneja el CPU
    nuevoPCB->PID = PID;
    inicializarMetricas(nuevoPCB->metricas);
    inicializarTiempos(nuevoPCB->tiempoEnEstado);

    free(clavePID);
    return nuevoPCB;
}

void inicializarMetricas(int vector[ESTADOS_CANTIDAD]) {
    for (int i = 0; i < ESTADOS_CANTIDAD; i++)
    {
        vector[i] = 0;
    }
}

void inicializarTiempos(double vector[ESTADOS_CANTIDAD]) {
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
    agregar_a_paquete(nuevoPaquete, pcb->tiempoEnEstado, sizeof(double)*ESTADOS_CANTIDAD);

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
    memcpy(nuevoPCB->tiempoEnEstado, list_get(elementosPCB, 3), sizeof(double) * ESTADOS_CANTIDAD);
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
    dictionary_remove_and_destroy(diccionarioTemporizadores, id, temporal_destroy);
}

void aumentarContadorEnEstado(estado_proceso ESTADO, pcb* pcb) {
    pcb->metricas[ESTADO] += 1;
}