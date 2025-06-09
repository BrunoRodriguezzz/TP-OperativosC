#include "pcb.h"

int GlobalPID = 1; //Inicializo en 1, después cuando incializo otro PCB lo incremento.
pthread_mutex_t mutexPID = PTHREAD_MUTEX_INITIALIZER;

pcb* crearPCB() {
    pcb* nuevoPCB = malloc(sizeof(pcb));

    if(nuevoPCB == NULL) { //Algo salio mal
        return NULL;
    }

    // Sección crítica: Acceso al PID Global
    pthread_mutex_lock(&mutexPID);
    nuevoPCB->PID = GlobalPID;
    GlobalPID += 1;
    pthread_mutex_unlock(&mutexPID);

    nuevoPCB->PC = 0; // Este valor lo maneja el CPU
    
    return nuevoPCB;
}
void enviarPCB(int conexion, pcb* pcb) {
    t_paquete* nuevoPaquete = crear_paquete();
    nuevoPaquete->codigo_operacion = PCB;
    agregar_a_paquete(nuevoPaquete, &pcb->PID, sizeof(int));
    agregar_a_paquete(nuevoPaquete, &pcb->PC, sizeof(int));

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
  
    list_destroy_and_destroy_elements(elementosPCB, free);
    return nuevoPCB;
}

void destruirPCB(pcb* PCB) {
    free(PCB);
}

void enviarPCB_a_memoria(pcb* pcb_resultado, int socket_memoria) {
    enviarPCB(socket_memoria, pcb_resultado);
    log_debug(logger, "Se envió el PCB (PID: %d, PC: %d) a Memoria", pcb_resultado->PID, pcb_resultado->PC);
}
