#include <planificadorCP.h>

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

void planificadorCortoPlazo() {
  while (1) {
    if(configKernel->algoritmo_corto_plazo == "SRT") {
      planificarConDesalojo(); // TODO: Implementar
    }
    else {
      planificarSinDesalojo(); // TODO: Implementar
    }
  }
}

void planificarConDesalojo() { // TODO: Implementar
    while (1) {
        sem_wait(&nuevo_proceso_ready);
        sem_wait(&habilitar_corto_plazo_desalojo); // Si entiendo bien el post de este semaforo se maneja en la parte de interrupciones

        // SI llego acá es porque hay un proceso en ready y hay una cpu disponible (o porque termino un proceso o porque la preempteamos)

        // 1) Saco el proceso de menor estimación de READY
        pthread_mutex_lock(&cola_ready);
          t_list* colaReady = dictionary_get(diccionarioColasDeEstados, ESTADO_READY);
          t_proceso* proceso = list_remove(colaReady, 0);
        pthread_mutex_unlock(&cola_ready);

        // 2) Compruebo si hay alguien ejecutándose y debo interrumpir 
        pthread_mutex_lock(&cola_exec);
          t_list* colaExec = dictionary_get(diccionarioColasDeEstados, ESTADO_EXEC);
          if (!list_is_empty(colaExec)) { // Si la cola no está vacía, hago la logica de comparación a ver si el proceso tiene estimación menor que el actual
              t_proceso* procesoExec = list_get(colaExec, 0);

              // Si el proceso tiene estimacion menor, lo preempto
              if (proceso-> estimacion < procesoExec-> estimacion) { // SI entra al IF es porque le queda menos tiempo al que estaba corriendo, entonces lo saca
                  list_remove(colaExec, 0);

                  // Me fijo cuanto tiempo estuvo corriendo el procesoExec en CPU para restarselo.
                  int  tiempoEjecutado = temporal_gettime(actual->temporizador);
                  actual->estimacion -= tiempoEjecutado;
                  temporal_destroy(actual->temporizador);
                  actual->temporizador = temporal_create();

                  // Le vuel EXEC → READY
                  actualizarMetricas(ESTADO_EXEC, ESTADO_READY, procesoExec);

                  // Reencolo al procesoExec en READY (manteniendo orden SJF)
                  pthread_mutex_lock(&cola_ready);
                    list_add_sorted(colaReady,
                                    procesoExec,
                                    (void*)compararPorEstimacion); // TODO, debería agregar el proceso que se interrumpe a la cola ready comparando con estimadores)
                  pthread_mutex_unlock(&cola_ready);

                  sem_post(&nuevo_proceso_ready);
              }
          }

        // 3) Pongo el proceso a ejecutar
          list_add(colaExec, proceso);
        pthread_mutex_unlock(&cola_exec);

        // 4) Métricas: READY → EXEC
        actualizarMetricas(ESTADO_READY, ESTADO_EXEC, proceso);

        // 5) Reinicio su temporizador para medir cuánto corre en EXEC
        temporal_destroy(proceso->temporizador);
        siguiente->temporizador = temporal_create();

        // 6) Mando el proceso a CPU
        enviarProcesoACPU(proceso);
    }
}



void planificarSinDesalojo() {
  while(1) {
    sem_wait(&nuevo_proceso_ready); // Espero a que haya un nuevo proceso en READY.
    sem_wait(&CPU_disponible); // Espero a que haya una CPU disponible.

    // Si estoy acá es que hay un nuevo proceso en READY y una CPU disponible.

    // Saco el primer proceso de la cola de READY
    pthread_mutex_lock(&cola_ready); // Bloqueo el mutex para la cola de READY
    t_list* colaReady = dictionary_get(diccionarioColasDeEstados, ESTADO_READY);
    t_proceso* proceso = list_remove(colaReady, 0); // Saco el primer proceso de la lista
    pthread_mutex_unlock(&cola_ready); // Desbloqueo el mutex

    pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
    t_list* colaExec = dictionary_get(diccionarioColasDeEstados, ESTADO_EXEC);
    list_add(colaExec, proceso); // Agrego el proceso a la cola de EXEC
    pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex

    actualizarMetricas(ESTADO_READY, ESTADO_EXEC, proceso);

    // Envio el proceso a la CPU
    enviarProcesoACPU(proceso); // TODO: Implementar
  }
}

void enviarProcesoACPU(t_proceso* proceso) {
  // No es necesario chequear si hay CPU libres, ya que el semaforo CPU_disponible ya lo chequeo.
  int conexion = encontrarCPULibre(); 
  if(conexion == -1) {
    log_error(logger, "No hay CPU libres para enviar el proceso %d", proceso->pid);
  }
  else {
    // TODO quizas haya q usar otra funcion.
    enviarPCB(proceso->pcb, conexion); // Envio el PCB a la CPU
  }
}

int encontrarCPULibre() { // Devuleve el socket o -1 en caso de que no encuentre
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todos los elementos del diccionario, es decir todas las conexiones dispatch.
  t_list* listaCPUsLibres = list_filter(listaCPUs, estaLibre); // Filtra las conexiones dispatch que están libres.
  list_destroy(listaCPUs); // Destruyo la lista de conexiones dispatch.
  if(list_size(listaCPUsLibres) == 0) {
    return -1; // No hay CPU libres
  }
  t_conexionCPU* conexionCPU = list_get(listaCPUsLibres, 0); // Obtengo la primera CPU libre.
  list_destroy(listaCPUsLibres); // Destruyo la lista de CPU libres.
  return conexionCPU->conexion; // Devuelvo la conexión de la primera CPU libre.
}

bool estaLibre(void* conexionCPU) {
  t_conexionCPU* conexion = (t_conexionCPU*) conexionCPU; // Cast a la estructura de conexión CPU
  return conexion->libre; // Devuelvo si la conexión está libre
}