#include "t_proceso.h"

t_dictionary* diccionarioColasDeEstados;

void inicializarDiccionarioEstados() {
    diccionarioColasDeEstados = dictionary_create();
    char* keys[7] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSPBLOCKED", "SUSPREADY", "EXIT"};
    for (int i = 0; i < 7; i++) {
        t_list* cola = list_create();
        dictionary_put(diccionarioColasDeEstados, keys[i], cola);
    }
}

t_proceso* crearProceso(char* rutaArchivoPseudocodigo, int tamanioProceso) {
    pthread_mutex_lock(&mutexProcesos);
    t_proceso* nuevoProceso = malloc(sizeof(t_proceso));
    if (nuevoProceso == NULL) {
        log_error(loggerKernel, "Error al crear el proceso");
        pthread_mutex_unlock(&mutexProcesos);
        return NULL;
    }
    nuevoProceso->estadoActual = NEW; // Estado inicial del proceso
    nuevoProceso->temporizadorActivo = -1; // No hay temporizador activo al inicio
    
    nuevoProceso->pcb = crearPCB();
    if (nuevoProceso->pcb == NULL) {
        free(nuevoProceso);
        log_error(loggerKernel, "Error al crear PCB");
        pthread_mutex_unlock(&mutexProcesos);
        return NULL;
    }
    
    nuevoProceso->rutaArchivoPseudocodigo = strdup(rutaArchivoPseudocodigo); // -> Puedo liberar la rutaArchivoPseudocodigo que me llega por parametro
    nuevoProceso->tamanioProceso = tamanioProceso;
    nuevoProceso->estimacion = configKernel->estimacionInicial; // Estimación inicial
    
    inicializarMetricas(nuevoProceso->metricas);
    inicializarTiempos(nuevoProceso->tiempos);

    nuevoProceso->temporizador = temporal_create(); // inicio el temporizador
    aumentarContadorEnEstado(NEW, nuevoProceso); // Aumento el contador de NEW
    agregarNew(nuevoProceso); // Agregar a la cola NEW, una especie de monitor.
    
    pthread_mutex_unlock(&mutexProcesos); // Desbloqueo el mutex de procesos
    log_info(loggerKernel, "## (%d) Se crea el proceso - Estado: NEW", nuevoProceso->pcb->PID); // LOG OBLIGATORIO

    return nuevoProceso;
}

void agregarNew(t_proceso* proceso) { 
    // Es el unico q no tiene gestionar métricas o temporizadores. (porque siempre se cargan en ready)
    pthread_mutex_lock(&cola_new); // Bloqueo el mutex para la cola de NEW
    t_list* colaNew = dictionary_get(diccionarioColasDeEstados, "NEW");

    if(strcmp(configKernel->algoritmo_ingreso_a_ready, "FIFO") == 0) { // -> Lo único que cambia es el orden de ingreso a la cola.
        list_add(colaNew, proceso); // FIFO -> Al final de la cola
        sem_post(&habilitar_largo_plazo); // Desbloqueo el semáforo para que el planificador largo plazo pueda actuar.
    }
    else if(strcmp(configKernel->algoritmo_ingreso_a_ready, "PMCP") == 0) {
        list_add_sorted(colaNew, proceso, ordenTamanio); // PMCP -> Ordenado por tamaño del proceso, de menor a mayor
        sem_post(&habilitar_largo_plazo); // Desbloqueo el semáforo para que el planificador largo plazo pueda actuar.
    }
    else {
        log_error(loggerKernel, "Algoritmo inválido en la configuracion: %s", configKernel->algoritmo_ingreso_a_ready);
    }

    pthread_mutex_unlock(&cola_new); // Desbloqueo el mutex
    // El post no está por fuera porque en caso de una algoritmo inválido, no quiero que se desbloquee el planificador de largo plazo.
}

void pasarProcesoAReady(t_proceso* proceso, estado_proceso estadoAnterior) { //Puedo pasar de NEW -> READY o BLOCKED -> READY o SUSP_BLOCKED -> SUSP_READY.
    // Solo pasa a READY, eliminarlo de NEW no es responsabilidad de esta función.
    agregarReadySegunAlgoritmo(proceso); // Lo agrega a la cola de READY según el algoritmo de ingreso a READY.

    actualizarMetricas(estadoAnterior, READY, proceso); // Actualizo las métricas del proceso

    if(strcmp(configKernel->algoritmo_corto_plazo, "SRT") == 0) { // Desbloqueo el semáforo para que el planificador corto plazo pueda actuar.
        sem_post(&habilitar_corto_plazo_desalojo); 
    }
    else {
        sem_post(&nuevo_proceso_ready); 
    }
}

void pasarSuspReady(t_proceso* proceso) {
    t_list* colaSuspReady = dictionary_get(diccionarioColasDeEstados, "SUSPREADY");

    // Sigue la misma lógica que agregarNew, pero para SUSP_READY.
    if(strcmp(configKernel->algoritmo_ingreso_a_ready, "FIFO") == 0) { // FIFO -> Al final de la cola
        pthread_mutex_lock(&cola_SUSP_READY); // Bloqueo el mutex para la cola de SUSP_READY
        list_add(colaSuspReady, proceso);
        pthread_mutex_unlock(&cola_SUSP_READY); // Desbloqueo el mutex
    }
    else if(strcmp(configKernel->algoritmo_ingreso_a_ready, "PMCP") == 0) { // PMCP -> Ordenado por tamaño del proceso, de menor a mayor
        pthread_mutex_lock(&cola_SUSP_READY); // Bloqueo el mutex para la cola de SUSP_READY
        list_add_sorted(colaSuspReady, proceso, ordenTamanio);
        pthread_mutex_unlock(&cola_SUSP_READY); // Desbloqueo el mutex
    }
    else {
        log_error(loggerKernel, "Algoritmo inválido en la configuracion: %s", configKernel->algoritmo_ingreso_a_ready);
        return; // No se puede pasar a SUSP_READY si el algoritmo es inválido.
    }
   
    actualizarMetricas(SUSP_BLOCKED, SUSP_READY, proceso); // Actualizo las métricas del proceso
    sem_post(&habilitar_largo_plazo); // Desbloqueo el semáforo para que el planificador de largo plazo pueda actuar.
}

void agregarReadySegunAlgoritmo(t_proceso* proceso) {
    pthread_mutex_lock(&cola_ready); // Bloqueo el mutex para la cola de READY
    log_debug(loggerKernel, "Agregando proceso %d a la cola READY", proceso->pcb->PID);
    t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY");
    
    if(strcmp(configKernel->algoritmo_corto_plazo, "FIFO") == 0) { // Solo cambia el orden de ingreso a la cola.
        list_add(colaReady, proceso);
    }
    else { // Es SJF o SRT (SJF con desalojo)
        list_add_sorted(colaReady, proceso, ordenEstimacion); 
    }
    pthread_mutex_unlock(&cola_ready); // Desbloqueo el mutex
}

void destruirProceso(t_proceso* proceso) {
    if (proceso != NULL) {
        free(proceso->rutaArchivoPseudocodigo);
        temporal_destroy(proceso->temporizador);
        destruirPCB(proceso->pcb);
        free(proceso);
    }
}

void inicializarMetricas(int vector[ESTADOS_CANTIDAD]) {
    for (int i = 0; i < ESTADOS_CANTIDAD; i++) {
        vector[i] = 0;
    }
}

void inicializarTiempos(int64_t vector[ESTADOS_CANTIDAD]) {
    for (int i = 0; i < ESTADOS_CANTIDAD; i++) {
        vector[i] = 0;
    }
}

void aumentarContadorEnEstado(estado_proceso ESTADO, t_proceso* proceso) {
    proceso->metricas[ESTADO] += 1;
}

bool ordenTamanio(void* a, void* b) {
    t_proceso* procesoA = (t_proceso*) a;
    t_proceso* procesoB = (t_proceso*) b;
    return procesoA->tamanioProceso <= procesoB->tamanioProceso;
}

bool ordenEstimacion(void* a, void* b) {
    t_proceso* procesoA = (t_proceso*) a;
    t_proceso* procesoB = (t_proceso*) b;
    return procesoA->estimacion <= procesoB->estimacion;
}

void finalizarProceso(void* arg) { // Este proceso es bloqueante, por lo que tiene que usarse desde un hilo.
    t_proceso* proceso = (t_proceso*) arg; 
    removerDeCola(proceso);

    actualizarMetricas(proceso->estadoActual, EXIT_ESTADO, proceso); // Actualizo las métricas del proceso

    if(informarFinalizacionProceso(proceso->pcb->PID)) {
        sem_post(&habilitar_largo_plazo); // Se libero espacio -> aviso al planificador de largo plazo.

        log_info(loggerKernel, "## %d - Métricas de estado: NEW %d %" PRId64 ", READY %d %" PRId64 ", EXEC %d %" PRId64 ", BLOCKED %d %" PRId64 ", SUSPBLOCKED %d %" PRId64 ", SUSPREADY %d %" PRId64 ", EXIT %d %" PRId64 "",
                proceso->pcb->PID,
                proceso->metricas[NEW], proceso->tiempos[NEW],
                proceso->metricas[READY], proceso->tiempos[READY],
                proceso->metricas[EXEC], proceso->tiempos[EXEC],
                proceso->metricas[BLOCKED], proceso->tiempos[BLOCKED],
                proceso->metricas[SUSP_BLOCKED], proceso->tiempos[SUSP_BLOCKED],
                proceso->metricas[SUSP_READY], proceso->tiempos[SUSP_READY],
                proceso->metricas[EXIT_ESTADO], proceso->tiempos[EXIT_ESTADO]);
        
        destruirProceso(proceso); // Destruyo el proceso
    }
}

bool informarFinalizacionProceso(int pid) {
    int conexion = crearConexionMemoria();
    if (conexion == -1) {
        log_error(loggerKernel, "No se pudo conectar a la memoria");
        return false;
    }

    // Le envio el pid a memoria
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = FINPROCESO;
    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);

    // Espero la respuesta de memoria
    int rta;
    recv(conexion, &rta, sizeof(int), 0); // Recibo la respuesta de memoria
    if (rta != 1) {
        log_error(loggerKernel, "No se pudo finalizar el proceso");
        return false;
    }
    close(conexion);
    return true;
}

void actualizarMetricas(estado_proceso estadoActual, estado_proceso estadoNuevo, t_proceso* proceso) {
    proceso->estadoActual = estadoNuevo; // Actualizo el estado actual del proceso
    aumentarContadorEnEstado(estadoNuevo, proceso); 

    // Actualizo los tiempos
    proceso->tiempos[estadoActual] += temporal_gettime(proceso->temporizador); // Sumo el tiempo que estuvo en el estado actual
    temporal_destroy(proceso->temporizador); // Destruyo el temporizador
    proceso->temporizador = temporal_create(); // Creo un nuevo temporizador

    proceso->estadoActual = estadoNuevo; // Actualizo el estado actual del proceso
    logearCambioEstado(proceso, estadoActual, estadoNuevo);
}

void logearCambioEstado(t_proceso *proceso, estado_proceso estadoActual, estado_proceso estadoNuevo) {
    char *estados[ESTADOS_CANTIDAD] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSPBLOCKED", "SUSPREADY", "EXIT"};

    log_info(loggerKernel, "## (%d) Pasa del estado %s al estado %s", proceso->pcb->PID, estados[estadoActual], estados[estadoNuevo]);
}

void removerDeCola(t_proceso* proceso) {
    char* estados[ESTADOS_CANTIDAD] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSPBLOCKED", "SUSPREADY", "EXIT"};
    bool eliminado = false;

    pthread_mutex_lock(lista_mutex[proceso->estadoActual]); // Bloqueo el mutex correspondiente al estado actual del proceso
    t_list* cola = dictionary_get(diccionarioColasDeEstados, estados[proceso->estadoActual]); // Consigo el diccionario correspondiente al estado actual del proceso
    eliminado = list_remove_element(cola, proceso); // Intento eliminar el proceso de la cola correspondiente
    pthread_mutex_unlock(lista_mutex[proceso->estadoActual]); // Desbloqueo el mutex correspondiente al estado actual del proceso

    if(!eliminado) {
        log_error(loggerKernel, "El proceso %d no se pudo eliminar de la cola %s", proceso->pcb->PID, estados[proceso->estadoActual]);
    }
}

void mostrarCola(t_list* cola, char* estado) {
    t_proceso* proceso;

    log_debug(loggerKernel, "Mostrando cola de estado %s:", estado);

    for(int i=0; i < list_size(cola); i++) {
        proceso = list_get(cola, i);
        log_debug(loggerKernel, "Proceso %d - Tamaño: %d - Estimacion: %ld", proceso->pcb->PID, proceso->tamanioProceso, proceso->estimacion);
    }
}