#include "planificacionLP.h"

void iniciarPlanificacionLargoPlazo() {
    // inicializarTodosLosSemaforos(); //TODO funcion, nose si va aca.
    pthread_t hiloPlanificador;
    pthread_create (&hiloPlanificador, NULL, planificadorLargoPlazo, NULL);
    pthread_join(hiloPlanificador, NULL);
}

void* planificadorLargoPlazo() {
    while(1) {
        sem_wait(&habilitar_largo_plazo); // Es un semaforo que indica 2 cosas: llego un proceso o se libero espacio. Por cualquiera planifico.
        procesarCola("SUSPREADY", &cola_SUSP_READY);
        procesarCola("NEW", &cola_new);
    }
}

void procesarCola(char* estado, pthread_mutex_t* mutex) { // Orden del paquete INIT_PROC: [tamaño proceso][ruta pseudocódigo][PID]
    pthread_mutex_lock(mutex); // Bloqueo el mutex para la cola
    t_list* cola = dictionary_get(diccionarioColasDeEstados, estado);
    pthread_mutex_unlock(mutex); // Desbloqueo el mutex
    t_proceso* proceso;
    while (!list_is_empty(cola)) {
        proceso = list_get(cola, 0); // Obtengo siempre el primero porque se que los agrego en orden.
        log_info(logger, "Estoy pidiendo espacio en memoria para el proceso %d", proceso->pcb->PID);
        if (solicitarEspacioMemoria(proceso->tamanioProceso)) {
            pasarProcesoAReady(proceso);
            pthread_mutex_lock(mutex); // Bloqueo el mutex para la cola
            list_remove(cola, 0);
            pthread_mutex_unlock(mutex); // Desbloqueo el mutex
            enviarInformacionMemoria(proceso); // Envio la info a memoria
        } else {
            break;
        }
    }
}

// void terminal() {
//     char* leido = readline("Para iniciar la planificacion de largo plazo, presione ENTER: ");
//     while(leido != NULL) {
//         free(leido);
//         leido = readline("Para iniciar la planificacion de largo plazo, presione unicamente ENTER: ");
//     }
//     iniciarPlanificacionLargoPlazo();
//     free(leido);
// }

// Cambio la función de terminal porque hasta donde entiendo readline no retorna null sino una cadena vacía al mandarle un enter

void terminal() {
    char* leido;
    do{
        leido = readline("Para iniciar la planificacion de largo plazo, presione ENTER: ");
        if (!leido){
            exit(1); // Si leido == NULL es o un error o un EOF
        }

    } while (strlen(leido) != 0);
    free(leido);
    iniciarPlanificacionLargoPlazo();
}

void enviarInformacionMemoria(t_proceso* proceso) {
    // Envio el tamanio, el archivo y el pid a memoria.
    int tamanio = proceso->tamanioProceso;
    char* rutaArchivo = proceso->rutaArchivoPseudocodigo;
    int pid = proceso->pcb->PID;

    // Envio a memoria
    int conexionMemoria = crearConexionMemoria();
    if (conexionMemoria == -1) {
        log_error(logger, "No se pudo conectar a la memoria");
        return;
    }

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INIT_PROC;
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    agregar_a_paquete(paquete, rutaArchivo, strlen(rutaArchivo) + 1);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, conexionMemoria);
    eliminar_paquete(paquete);
    close(conexionMemoria);
}

void crearProcesoInicial(char* archivo_pseudocodigo, char* tamanio) {
    log_info(logger, "Creando proceso inicial");
    int tamanioProceso = atoi(tamanio); // Transforma el tamanio a int
    t_proceso* proceso = crearProceso(archivo_pseudocodigo, tamanioProceso);
    agregarNew(proceso);
}

/*
Pasos planificador LP:
1. Empieza en STOP y se inicia con un ENTER
2. Se empieza a ejecutar.
3. Cuando llega un proceso a la cola NEW, se lo planifica dependendiendo del algoritmo.
    FIFO: First In First Out, sencillo.
    PMCP: Proceso Más Corto Primero. Hay que dejar la cola ordenada. 
3.1: Si memoria tiene espacio el proceso se lo manda a READY, y despues se sigue planificando. 
3.2: Si no hay espacio en memoria, se lo deja en NEW y se espera a que se haya terminado un proceso. 
4. Puede darse que llegue un proceso cuando la memoria no tenia espacio. 
    Si el algoritmo es FIFO, se lo deja en NEW y se espera a que haya espacio.
    Si el algoritmo es PMCP, se tiene que revisar si hay espacio en memoria para ese proceso. 
*/