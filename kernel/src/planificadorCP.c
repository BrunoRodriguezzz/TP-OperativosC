#include <planificadorCP.h>
#include <a.out.h>
/*
Cuando planifica el planificador a corto plazo?

- Cuando un proceso pasa a estado READY.
  - Se pueden dar dos condiciones:
    - Estamos trabajando sin desalojo -> Solo envio un proceso si hay alguna CPU libre.
    - Estamos trabajando con desalojo -> Lo mismo que antes, pero reviso si hay un proceso con estimacion mayor al que llego -> desalojo.
- cuando se libera una de las CPU.
  - Esto lo sabemos a través de las conexiones dispach que constantemente están escuchando a las CPU.

Para eso vamos a usar dos semaforos: (Esto aplica a planificaciones sin desalojo)
  - Uno va a ser la cantidad de CPU libres.
  - Otro va a ser la cantidad de procesos en READY. 
La ventaja de esto es que solo planifico si hay una CPU libre y un proceso en READY.

Para desalojo vamos a usar un solo semáforo que va a informar dos cosas: 
  - Un proceso llego a ready -> planifico.
  - Un proceso se libero -> planifico.

Cuando trabajamos sin desalojo:
- El que sea FIFO o SJF no afecta a la hora de elegir el proceso a ejecutar, ya que solo se ejecuta el primero que llega.
  - Esto es considerando que SIEMPRE la lista este ordenada por el algoritmo de corto plazo.

Cosas por hacer: 
    - Alguna funcion que me permita saber si hay cpu libres
*/

void planificarConDesalojo() {
    while (1) {
        // Espero que llegue al menos un proceso a READY
        sem_wait(&nuevo_proceso_ready);

        // 1) Extraigo el proceso de menor estimación de READY
        pthread_mutex_lock(&cola_ready);
          t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY");
          t_proceso* nuevo = list_remove(colaReady, 0);
        pthread_mutex_unlock(&cola_ready);

        // 2) Me fijo si hay una CPU libre para hacer sin desalojo
        t_conexionCPU* cpuLibre = encontrarCPULibre();
        if (cpuLibre->conexion >= 0) {
            pthread_mutex_lock(&cola_exec);
              t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
              list_add(colaExec, nuevo);
            pthread_mutex_unlock(&cola_exec);

            // — Métricas READY→EXEC
            actualizarMetricas(READY, EXEC, nuevo);

            // — Envío directamente a esa CPU
            enviarPCB(cpuLibre->conexion, nuevo->pcb);
            continue;
        }

        // 3) Si no hay CPU libre, busco candidato a desalojo
        pthread_mutex_lock(&cola_exec); 
          t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");

          // Encuentra el índice del proceso con mayor ráfaga restante real
          int idxMax = buscarIndiceConMayorEstimacion(colaExec);
          t_proceso* candidato = NULL;
          if (idxMax >= 0) {
            candidato = list_get(colaExec, idxMax);
            list_remove(colaExec, idxMax);
          }
        pthread_mutex_unlock(&cola_exec);

        if (idxMax >= 0) {
          int64_t restoCandidato = calcularEstimacionRestante(candidato);
          if (nuevo->estimacion < restoCandidato) {
            // Tengo un candidato para desalojar.
            //t_conexionCPU* cpuInt = encontrarCpuPorPid(candidato->pcb->PID);
            //enviarInterruptCPU(cpuInt, MOTIVO_INTERRUPT); No funciona porque no sabe que es el MOTIVO_INTERRUP

            // Actualizo la estimación del candidato
            candidato->estimacion = restoCandidato;

            // Métricas y temporizador: EXEC → READY
            actualizarMetricas(EXEC, READY, candidato);

            // Reencolo al candidato en READY (manteniendo SJF)
            pthread_mutex_lock(&cola_ready);
              list_add_sorted(colaReady,
                              candidato,
                              ordenEstimacion);
            pthread_mutex_unlock(&cola_ready);

            // Aviso al planificador a largo plazo de un ready extra
            sem_post(&habilitar_largo_plazo); 

            // Marco al nuevo como EXEC
            pthread_mutex_lock(&cola_exec);
              t_list* colaExec2 = dictionary_get(diccionarioColasDeEstados, "EXEC");
              list_add(colaExec2, nuevo);
            pthread_mutex_unlock(&cola_exec);

            // READY→EXEC
            actualizarMetricas(READY, EXEC, nuevo);
            temporal_destroy(nuevo->temporizador);
            nuevo->temporizador = temporal_create();

            // Despacho del nuevo en la misma CPU que liberamos
            enviarProcesoACPU(nuevo);
            continue;
          } else {
            // No se preemite: devuelvo candidato a EXEC y reencolo nuevo en READY
            pthread_mutex_lock(&cola_exec);
              list_add(colaExec, candidato);
            pthread_mutex_unlock(&cola_exec);
            pthread_mutex_lock(&cola_ready);
              list_add_sorted(colaReady,
                              nuevo,
                              ordenEstimacion);
            pthread_mutex_unlock(&cola_ready);
          }
        }
    }
}

void* planificadorCortoPlazo(void* arg) {
  log_debug(loggerKernel, "Iniciando planificador de corto plazo, con algoritmo: %s", configKernel->algoritmo_corto_plazo);
  if(strcmp(configKernel->algoritmo_corto_plazo, "SRT") == 0) {
    planificarConDesalojo();
  }
  else {
    planificarSinDesalojo();
  }

  return NULL;
}

void planificarSinDesalojo() {
  while(1) {
    sem_wait(&nuevo_proceso_ready); // Espero a que haya un nuevo proceso en READY.
    sem_wait(&CPU_disponible); // Espero a que haya una CPU disponible.

    log_debug(loggerKernel, "Hay un nuevo proceso en READY y una CPU disponible");
    // Si estoy acá es que hay un nuevo proceso en READY y una CPU disponible.

    // Saco el primer proceso de la cola de READY
    pthread_mutex_lock(&cola_ready); // Bloqueo el mutex para la cola de READY
    t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY");
    t_proceso* proceso = list_remove(colaReady, 0); // Saco el primer proceso de la lista
    pthread_mutex_unlock(&cola_ready); // Desbloqueo el mutex

    pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
    t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
    list_add(colaExec, proceso); // Agrego el proceso a la cola de EXEC
    pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex

    actualizarMetricas(READY, EXEC, proceso);

    // Envio el proceso a la CPU
    enviarProcesoACPU(proceso); 
  }
}
// Le avisamos a memoria que tiene que swapear el proceso
// solicitarSWAP(proceso); // --> hay más espacio en memoria entonces hay que replanificar 
// sem_post(&habilitar_largo_plazo); // Avisamos al planificador a largo plazo que tiene que replanificar

void solicitarSWAP(t_proceso* proceso) {
  // Tenemos que avisarle a memoria que swapee el proceso.
  int conexionMemoria = crearConexionMemoria(); // Creamos la conexion con memoria
  if (conexionMemoria == -1) {
    log_error(loggerKernel, "No se pudo conectar a la memoria para solicitar SWAP");
    return;
  }
  t_paquete* paquete = crear_paquete(); // Creamos el paquete
  paquete->codigo_operacion = SWAP_IN; // Le asignamos el codigo de operacion SWAP
  agregar_a_paquete(paquete, &proceso->pcb->PID, sizeof(int)); // Agregamos el PID del proceso al paquete
  enviar_paquete(paquete, conexionMemoria); // Enviamos el paquete a memoria
  eliminar_paquete(paquete); // Eliminamos el paquete
  int respuesta;
  if (recv(conexionMemoria, &respuesta, sizeof(int), 0) <= 0) { // Recibimos la respuesta de memoria
    log_error(loggerKernel, "Error al recibir respuesta de memoria al solicitar SWAP");
    liberar_conexion(conexionMemoria); // Liberamos la conexion
    return;
  }
  if (respuesta == -1) {
    log_error(loggerKernel, "No se pudo realizar el SWAP del proceso %d", proceso->pcb->PID);
    liberar_conexion(conexionMemoria); // Liberamos la conexion
    return; // No se pudo realizar el SWAP
  }
  log_debug(loggerKernel, "SWAP del proceso %d solicitado correctamente", proceso->pcb->PID);
  liberar_conexion(conexionMemoria); // Liberamos la conexion
}