#include "planificacionLP.h"

void iniciarPlanificacionLargoPlazo() {
    pthread_t hiloPlanificador;
    pthread_create (&hiloPlanificador, NULL, planificadorLargoPlazo, NULL);

    pthread_t hiloPlanificadorCP;
    pthread_create (&hiloPlanificadorCP, NULL, planificadorCortoPlazo, NULL);

    pthread_join(hiloPlanificador, NULL);
    pthread_join(hiloPlanificadorCP, NULL);
}

void* planificadorLargoPlazo() {
    while(1) {
        sem_wait(&habilitar_largo_plazo); // Es un semaforo que indica 2 cosas: llego un proceso o se libero espacio. Por cualquiera planifico.
        procesarCola("SUSPREADY", &cola_SUSP_READY, solicitarSwapOut);
        procesarCola("NEW", &cola_new, enviarInformacionMemoria);
    }
}

void procesarCola(char* estado, pthread_mutex_t* mutex, bool (*accion)(t_proceso*)) { // Orden del paquete INIT_PROC: [tamaño proceso][ruta pseudocódigo][PID]
    pthread_mutex_lock(mutex); // Bloqueo el mutex para la cola
    t_list* cola = dictionary_get(diccionarioColasDeEstados, estado); // Obtengo la cola del estado: SUSP_READY o NEW
    pthread_mutex_unlock(mutex); // Desbloqueo el mutex
    t_proceso* proceso;
    while (!list_is_empty(cola)) {
        proceso = list_get(cola, 0); // Obtengo siempre el primero porque se que los agrego en orden.
        if (solicitarEspacioMemoria(proceso->tamanioProceso)) {
            if(accion(proceso)) { // Se creo el proceso o salio bien el SWAP_OUT
                pasarProcesoAReady(proceso, NEW);
                pthread_mutex_lock(mutex); // Bloqueo el mutex para la cola
                list_remove(cola, 0); // Saco el proceso de la cola
                pthread_mutex_unlock(mutex); // Desbloqueo el mutex
            } 
        } else {
            break;
        }
    }
}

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

bool enviarInformacionMemoria(t_proceso* proceso) {
    // Envio el tamanio, el archivo y el pid a memoria.
    int tamanio = proceso->tamanioProceso;
    char* rutaArchivo = proceso->rutaArchivoPseudocodigo;
    int pid = proceso->pcb->PID;

    // Envio a memoria
    int conexionMemoria = crearConexionMemoria();
    if (conexionMemoria == -1) {
        return false; // No se pudo conectar a memoria
    }

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = INIT_PROC;
    agregar_a_paquete(paquete, &tamanio, sizeof(int));
    agregar_a_paquete(paquete, rutaArchivo, strlen(rutaArchivo) + 1);
    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, conexionMemoria);
    eliminar_paquete(paquete);
    log_debug(loggerKernel, "Enviado a memoria: Tamanio: %d, Archivo: %s, PID: %d", tamanio, rutaArchivo, pid);

    int respuesta;
    recv(conexionMemoria, &respuesta, sizeof(int), 0); // De esta forma espero a que memoria termine de crear el proceso.
    close(conexionMemoria);

    if(respuesta != 1) {
        log_error(loggerKernel, "No se pudo crear el proceso en memoria. Respuesta: %d", respuesta);
        return false;
    }
    return true; // Proceso creado exitosamente en memoria
}

bool solicitarSwapOut(t_proceso* proceso) {
    // Enviar a memoria el pedido de swap out
    int conexionMemoria = crearConexionMemoria();
    if (conexionMemoria == -1) {
        log_error(loggerKernel, "No se pudo conectar a la memoria para solicitar swap out");
        return false;
    }

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = SWAP_OUT;
    agregar_a_paquete(paquete, &proceso->pcb->PID, sizeof(int));
    enviar_paquete(paquete, conexionMemoria);
    eliminar_paquete(paquete);

    int respuesta;
    recv(conexionMemoria, &respuesta, sizeof(int), 0); // Espero la respuesta de memoria
    close(conexionMemoria);

    if (respuesta != 1) {
        log_error(loggerKernel, "No se pudo realizar el swap out del proceso %d. Respuesta: %d", proceso->pcb->PID, respuesta);
        return false; // No se pudo realizar el swap out
    }
    return true;
}

void crearProcesoInicial(char* archivo_pseudocodigo, char* tamanio) {
    int tamanioProceso = atoi(tamanio); // Transforma el tamaño a int
    crearProceso(archivo_pseudocodigo, tamanioProceso);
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