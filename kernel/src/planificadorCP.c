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

// void planificarConDesalojo() {
//     while (1) {
//         // Espero que llegue al menos un proceso a READY
//         log_debug(loggerKernel, "Estoy por planificar.");
//         sem_wait(&habilitar_corto_plazo_desalojo);
//         log_debug(loggerKernel, "Estoy planificando.");

//         // 1) Extraigo el proceso de menor estimación de READY
//         pthread_mutex_lock(&cola_ready);
//         t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY");
//         pthread_mutex_unlock(&cola_ready);
//         if(list_is_empty(colaReady)) {
//           log_warning(loggerKernel, "La cola de ready estaba vacía.");
//         }
//         else {
//           t_proceso* nuevo = list_remove(colaReady, 0);
//           // 2) Me fijo si hay una CPU libre para hacer sin desalojo
//           t_conexionCPU* cpuLibre = encontrarCPULibre();
//           if (cpuLibre != NULL) {
//               pthread_mutex_lock(&cola_exec);
//                 log_debug(loggerKernel, "Hay CPU libre");
//                 t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
//                 list_add(colaExec, nuevo);
//               pthread_mutex_unlock(&cola_exec);

//               // — Métricas READY→EXEC
//               actualizarMetricas(READY, EXEC, nuevo);

//               // — Envío directamente a esa CPU
//               enviarProcesoACPU(nuevo);
//           }
//           else {
//             log_debug(loggerKernel, "Estoy tratando de desalojar.");
//             // 3) Si no hay CPU libre, busco candidato a desalojo
//             pthread_mutex_lock(&cola_exec); 
//             t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");

//             // Encuentra el índice del proceso con mayor ráfaga restante real
//             int idxMax = buscarIndiceConMayorEstimacion(colaExec);
//             t_proceso* candidato = NULL;
//             if (idxMax >= 0) {
//               candidato = list_get(colaExec, idxMax);
//               list_remove(colaExec, idxMax);
//             }
//             pthread_mutex_unlock(&cola_exec);
//             log_debug(loggerKernel, "Encontre el candidato con mayor estimación.");

//             if (idxMax >= 0) {
//               int64_t restoCandidato = calcularEstimacionRestante(candidato);
//               if (nuevo->estimacion < restoCandidato) {
//                 log_debug(loggerKernel, "VOY A DESALOJAR.");
//                 // Tengo un candidato para desalojar.
//                 t_conexionCPU* cpuInt = encontrarCpuPorPid(candidato->pcb->PID);
//                 enviarInterruptCPU(cpuInt, INTERRUPCION); 
//                 log_debug(loggerKernel, "Mande interrupción");
//                 // Actualizo la estimación del candidato
//                 candidato->estimacion = restoCandidato;

//                 // Métricas y temporizador: EXEC → READY
//                 actualizarMetricas(EXEC, READY, candidato);
                
//                 log_info(loggerKernel, "## (%d) - Proceso desalojado por SJF/SRT", candidato->pcb->PID); // LOG OBLIGATORIO

//                 // Reencolo al candidato en READY (manteniendo SJF)
//                 pthread_mutex_lock(&cola_ready);
//                   list_add_sorted(colaReady,
//                                   candidato,
//                                   ordenEstimacion);
//                 pthread_mutex_unlock(&cola_ready);

//                 // Aviso al planificador a largo plazo de un ready extra
//                 sem_post(&habilitar_largo_plazo); 

//                 // Marco al nuevo como EXEC
//                 pthread_mutex_lock(&cola_exec);
//                   t_list* colaExec2 = dictionary_get(diccionarioColasDeEstados, "EXEC");
//                   list_add(colaExec2, nuevo);
//                 pthread_mutex_unlock(&cola_exec);

//                 // READY→EXEC
//                 actualizarMetricas(READY, EXEC, nuevo);
//                 temporal_destroy(nuevo->temporizador);
//                 nuevo->temporizador = temporal_create();
//                 log_debug(loggerKernel, "Estoy por entrar en enviar proceso CPU, donde rompe.");
//                 // Despacho del nuevo en la misma CPU que liberamos
//                 enviarProcesoACPU(nuevo); // Estoy tratando de enviar un proceso y cuando busca, busca una CPU libre
//                 continue;
//                 } 
//                 else {
//                   log_debug(loggerKernel, "NO VOY A DESALOJAR.");
//                   // No se preemite: devuelvo candidato a EXEC y reencolo nuevo en READY
//                   pthread_mutex_lock(&cola_exec);
//                     list_add(colaExec, candidato);
//                   pthread_mutex_unlock(&cola_exec);
//                   pthread_mutex_lock(&cola_ready);
//                     list_add_sorted(colaReady,
//                                     nuevo,
//                                     ordenEstimacion);
//                   pthread_mutex_unlock(&cola_ready);
//                 }
//               }
//           }        
//       }
//     }
// }

void planificarConDesalojo() {
  while(1) {
    log_debug(loggerKernel, "Estoy por planificar");
    sem_wait(&habilitar_corto_plazo_desalojo); // Si paso este semáforo es porque: Se libero una CPU o me llego un nuevo proceso.
    log_debug(loggerKernel, "Estoy planificando");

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
        t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY");
        t_proceso* proceso = list_remove(colaReady, 0); // Saco el primer proceso de la lista
        pthread_mutex_unlock(&cola_ready); // Desbloqueo el mutex
        pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
        t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
        list_add(colaExec, proceso); // Agrego el proceso a la cola de EXEC
        pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex
        actualizarMetricas(READY, EXEC, proceso);
        enviarProcesoCpuEspecifica(nuevoProceso, cpuLibre); // Envio el proceso a esa CPU en particular.
      }
      else { // No hay una CPU libre --> Tengo que intentar desalojar.
        log_debug(loggerKernel, "Estoy intentado desalojar");

        // Consigo el proceso con la mayor estimación:
        pthread_mutex_lock(&cola_exec);
        t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
        int indiceProceso = buscarIndiceConMayorEstimacion(colaExec);

        if(indiceProceso == -1) { // No pudo recorrer la lista --> ERROR
          log_error(loggerKernel, "No se pudo obtener el proceso con mayor estimación, finalizando el proceso nuevo PID: %d", nuevoProceso->pcb->PID);
          pthread_mutex_unlock(&cola_exec); // Habilito de nuevo el mutex
          finalizarProceso(nuevoProceso);
        }
        else { // Si encontre un proceso.
          t_proceso* candidatoDesalojo = list_get(colaExec, indiceProceso);
          pthread_mutex_unlock(&cola_exec);
          int64_t estimacionRestante = calcularEstimacionRestante(candidatoDesalojo);
          log_debug(loggerKernel,"Estoy comparando para desalojar: Nuevo con PID: %d con estimación: %" PRId64" y en ejecución PID: %d con estimación: %" PRId64,
          nuevoProceso->pcb->PID, nuevoProceso->estimacion, candidatoDesalojo->pcb->PID, candidatoDesalojo->estimacion);

          if(nuevoProceso->estimacion < estimacionRestante) { // TENGO QUE DESALOJAR
            log_debug(loggerKernel, "Voy a desalojar");

            t_conexionCPU* cpuInt = encontrarCpuPorPid(candidatoDesalojo->pcb->PID);
            enviarInterruptCPU(cpuInt, INTERRUPCION); 
            log_debug(loggerKernel, "Mande interrupción"); // ACá deberíamos esperar a que se termine de desalojar??

            candidatoDesalojo->estimacion = estimacionRestante; // Actualizo su nueva estimación
            log_info(loggerKernel, "## (%d) - Proceso desalojado por SJF/SRT", candidatoDesalojo->pcb->PID); // LOG OBLIGATORIO

            pthread_mutex_lock(&cola_exec);
            list_remove(colaExec, indiceProceso); // Elimino el candidato de la cola de EXEC
            list_add(colaExec, nuevoProceso); // Agrego el nuevo proceso a la cola de EXEC
            pthread_mutex_unlock(&cola_exec);

            pthread_mutex_lock(&cola_ready);
            list_remove(colaReady, 0); // Elimino el nuevo proceso de la cola de READY
            list_add_sorted(colaReady, candidatoDesalojo, ordenEstimacion); // Agrego de forma ordenada el candidato a la cola READY
            pthread_mutex_unlock(&cola_ready);

            actualizarMetricas(EXEC, READY, candidatoDesalojo);
            actualizarMetricas(READY, EXEC, nuevoProceso);

            enviarProcesoCpuEspecifica(nuevoProceso, cpuInt);
            // No planifico porque ya determine que mande un proceso --> No tengo que mandar otro.
          }
          else {
            log_debug(loggerKernel, "NO voy a desalojar.");
          }
        }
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
