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
  while(1) {
    sem_wait(&habilitar_corto_plazo_desalojo); // Si paso este semáforo es porque: Se libero una CPU o me llego un nuevo proceso.

    // Consigo el proceso con menor estimación
    pthread_mutex_lock(&cola_ready);
    t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY");
    t_proceso* nuevoProceso = NULL;
    if(!list_is_empty(colaReady)) { // Si la lista no esta vacia --> Consigo el elemento con la estimación más baja
      nuevoProceso = list_get(colaReady, 0);
    }
    pthread_mutex_unlock(&cola_ready);

    if(nuevoProceso != NULL) { // Consegui un nuevo proceso.
      t_conexionCPU* cpuLibre = encontrarCPULibre();
      if(cpuLibre != NULL) { // Hay una CPU disponible --> No tengo que desalojar.
        // Hago lo mismo que sin desalojo
        pthread_mutex_lock(&cola_ready); // Bloqueo el mutex para la cola de READY
        colaReady = dictionary_get(diccionarioColasDeEstados, "READY"); // Consigo la cola de READY de nuevo (podría haber cambiado)
        list_remove_element(colaReady, nuevoProceso); // Elimino el nuevo proceso de la cola de READY
        pthread_mutex_unlock(&cola_ready); // Desbloqueo el mutex
        pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
        t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
        list_add(colaExec, nuevoProceso); // Agrego el proceso a la cola de EXEC
        pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex
        actualizarMetricas(READY, EXEC, nuevoProceso);
        enviarProcesoCpuEspecifica(nuevoProceso, cpuLibre); // Envio el proceso a esa CPU en particular.
      }
      else { // No hay una CPU libre --> Tengo que intentar desalojar.
        // Consigo el proceso con la mayor estimación:
        pthread_mutex_lock(&cola_exec);
        t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
        t_proceso* candidatoDesalojo = buscarIndiceConMayorEstimacion(colaExec);

        if(candidatoDesalojo == NULL) { // No pudo recorrer la lista --> Puede haber terminado el proceso que justo ocupaba la CPU.
          cpuLibre = encontrarCPULibre(); // Vuelvo a buscar una CPU libre
          if(cpuLibre != NULL) { // Si había una CPU libre, no hay que desalojar.
            pthread_mutex_lock(&cola_ready); // Bloqueo el mutex para la cola de READY
            colaReady = dictionary_get(diccionarioColasDeEstados, "READY"); // Consigo la cola de READY de nuevo (podría haber cambiado)
            list_remove_element(colaReady, nuevoProceso); // Elimino el nuevo proceso de la cola de READY
            pthread_mutex_unlock(&cola_ready); // Desbloqueo el mutex
            t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
            list_add(colaExec, nuevoProceso); // Agrego el proceso a la cola de EXEC
            pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex
            actualizarMetricas(READY, EXEC, nuevoProceso);
            enviarProcesoCpuEspecifica(nuevoProceso, cpuLibre); // Envio el proceso a esa CPU en particular.
          }
          else {
            log_error(loggerKernel, "No hay procesos en EXEC, ni CPU libres");
            pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex
          }
        }
        else { // Si encontre un proceso.
          pthread_mutex_unlock(&cola_exec);
          int64_t estimacionRestante = calcularEstimacionRestante(candidatoDesalojo);
          log_debug(loggerKernel,"Estoy comparando para desalojar: Nuevo con PID: %d con estimación: %" PRId64" y en ejecución PID: %d con estimación: %" PRId64,
          nuevoProceso->pcb->PID, nuevoProceso->estimacion, candidatoDesalojo->pcb->PID, estimacionRestante);

          if(nuevoProceso->estimacion < estimacionRestante) { // TENGO QUE DESALOJAR --> Es bloqueante --> Se hace en otro hilo
            log_debug(loggerKernel, "Voy a desalojar");
            realizarDesalojo(candidatoDesalojo, nuevoProceso); // Realizo el desalojo
          }
        }
      }
    }
  }
}

void* planificadorCortoPlazo(void* arg) {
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
