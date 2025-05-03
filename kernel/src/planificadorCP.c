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
        sem_wait(&nuevo_proceso_ready); // Creo que deberia ser un solo semaforo. (con la implentacion de ahora espera a q haya un nuevo proceso en ready y "algo q lo habilite" -> estamos haciendo lo mismo que sin desalojo)
        sem_wait(&habilitar_corto_plazo_desalojo); // Si entiendo bien el post de este semaforo se maneja en la parte de interrupciones ||| La parte de interrupciones es un canal que tiene el kernel para avisar ala CPU que finalice el proceso.
        // Puede ser util para saber que "saco" el proceso que estaba ejecutando, pero esto deberiamos hacerlo cuando estemos desalojando, no antes de empezar el algoritmo.

        // Si llego hasta aca es porque tengo que replanificar -> llego un proceso a READY o se libero una CPU.
        // Lo importante es que como estamos con desalojo, no me tiene que importar si hay una CPU libre.

        // 1) Saco el proceso de menor estimación de READY
        pthread_mutex_lock(&cola_ready);
          t_list* colaReady = dictionary_get(diccionarioColasDeEstados, ESTADO_READY);
          t_proceso* proceso = list_remove(colaReady, 0);
        pthread_mutex_unlock(&cola_ready);

        // 2) Compruebo si hay alguien ejecutándose y debo interrumpir 
        // Quizas te sirva mas una funcion que hice que es encontrarCPULibre, que devuelve el socket de la CPU libre o -1 si no hay. Porq el tamaño no te va a aportar tanta info.
        // De esta forma si te devuelve -1 revisas si tenes que desalojar.
        pthread_mutex_lock(&cola_exec);
        t_list* colaExec = dictionary_get(diccionarioColasDeEstados, ESTADO_EXEC);
        if (!list_is_empty(colaExec)) { // Si la cola no está vacía, hago la logica de comparación a ver si el proceso tiene estimación menor que el actual
            t_proceso* procesoExec = list_get(colaExec, 0);  // Aca comparamos con el primero, nose si es correcto. Tenemos que asegurarnos de comparar con el que tenga la mayor estimacion.
            // El problema es que esa estimacion cambia durante el tiempo de ejecución asiq creo que vamos a tener que hacer calculo a todos los que esten ejecutandose y de ahi sacar el mayor.
            // Podria estar bueno envolver esta lógica en una funcion.

            // Quizas no me explico bien con el tema de ejecucion, pero la idea es que comparas con lo que le queda por ejecutar al proceso no lo que estimaste al principio.
            // Si un proceso tiene una estimacion de 3 y ejecuto 2, le queda 1 -> no lo desalojas por uno cuya estimacion sea 2 aunque sea menor que la estimacion que tiene el otro.
            // Por eso tenes que comparar en el momento con todos los que esten ejecutandose.

            // Si el proceso tiene estimacion menor, lo preempto
            if (proceso-> estimacion < procesoExec-> estimacion) { // Esto esta mal porq la estimacion cambia durante el tiempo de ejecucion.
                
                list_remove(colaExec, 0);

                // Me fijo cuanto tiempo estuvo corriendo el procesoExec en CPU para restarselo.
                int  tiempoEjecutado = temporal_gettime(actual->temporizador);
                actual->estimacion -= tiempoEjecutado;
                temporal_destroy(actual->temporizador);
                actual->temporizador = temporal_create();
                // Básicamente lo que hiciste aca arriba, pero cuando comparas tenes q tener cuidado de no cambiar el valor de la estimacion original. No tiene efecto.

                // Le vuel EXEC → READY
                actualizarMetricas(ESTADO_EXEC, ESTADO_READY, procesoExec);

                // Reencolo al procesoExec en READY (manteniendo orden SJF)
                pthread_mutex_lock(&cola_ready);
                  list_add_sorted(colaReady,
                                  procesoExec,
                                  ordenEstimacion); // TODO, debería agregar el proceso que se interrumpe a la cola ready comparando con estimadores)
                                  // ahi agregue la funcion, creo q te refirias a esto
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

int buscarIndiceConMayorEstimacion(t_list* colaExec) { 
    int indiceProc = -1;
    int64_t estMax = -1;
    int size = list_size(colaExec);
    for (int i = 0; i < size; i++) {
        t_proceso* proc = list_get(colaExec, i);
        int64_t estimacionRestante = calcularEstimacionRestante(proc);
        if (estimacionRestante > estMax) { // Compara contra lo que le queda, no contra la estimacion original.
            estMax = estimacionRestante;
            indiceProc = i;
        }
    }
    return indiceProc;
}

int64_t calcularEstimacionRestante(t_proceso* proceso) { // Calcula lo que le quedaría por ejecutar al proceso. NO TIENE EFECTO
    int64_t tiempoEjecutado = temporal_gettime(proceso->temporizador);
    return proceso->estimacion - tiempoEjecutado;
}

void actualizarEstimacion(t_proceso* proceso) {
    if(proceso->tiempos[ESTADO_EXEC] == 0) { // Si es la primera vez que entra a EXEC -> no tengo estimacion previa
        proceso->estimacion = configKernel->estimacionInicial; // Le asigno la estimacion inicial
    }
    else { // Actualizo la estimacion con la formula de SJF
        proceso->estimacion = (configKernel->alfa * temporal_gettime(proceso->temporizador)) + ((1 - configKernel->alfa) * proceso->estimacion);
        // TODO: Este temporizador deberia reiniciarse, pero no si se hace acá. Hay q decidir.
    }
}

void planificadorCortoPlazo() {
  if(configKernel->algoritmo_corto_plazo == "SRT") {
    planificarConDesalojo();
  }
  else {
    planificarSinDesalojo();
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
  // No es necesario chequear si hay CPU libres, ya que el semaforo CPU_disponible ya lo chequeo. Esto es para Sin Desalojo.
  t_conexionCPU* conexionCPU = encontrarCPULibre(); 
  if(conexionCPU == NULL) {
    log_error(logger, "No hay CPU libres para enviar el proceso %d", proceso->pid);
  }
  else {
    // TODO quizas haya q usar otra funcion.
    enviarPCB(conexionCPU->conexion, proceso->pcb); // Envio el PCB a la CPU
    pthread_t hiloCPU;
    pthread_create(&hiloCPU, NULL, atenderCPU, (void*) conexionCPU); // Creo un hilo para atender la CPU a la que le envio el PCB.
    pthread_detach(hiloCPU); 
  }
}

void* atenderCPU(void* arg) { // TODO: Agregar codigos de operacion a las utils.
  t_conexionCPU* conexionCPU =  (t_conexionCPU*) arg; 
  while (1) {
      int codigoOperacion = recibir_operacion(conexionCPU->conexion); // Recibo la operacion de la CPU
      switch (codigoOperacion) { // TODO: Ir completando.
        case INIT_PROC: // Llega con dos paramtros: primero el nombre del archivo pseudocodigo y segundo el tamanio del proceso. 
          t_list* lista = recibir_paquete(conexionCPU->conexion); // TODO: Ver como nos lo manda memoria
          char* rutaArchivo = list_get(lista, 0); // Obtengo la ruta del archivo pseudocodigo
          int tamanio = atoi(list_get(lista, 1)); // TODO: Esta parte puede estar mal.
          crearProceso(rutaArchivo, tamanio);
          list_destroy_and_destroy_elements(lista, free); // Destruyo la lista y los elementos que contiene
          // TODO: Como inmediatamente vuelve a ejecutar tenemos dos opciones: No hacer nada (si CPU no se bloquea) o avisarle a memoria que ya no tiene que esperar (o mandarle el mismo proceso).
          break;
        case EXIT: // Nos llega sin parametros.
          t_proceso* proceso = conseguirProcesoPorPID(conexionCPU->pidEjecutando); // TODO: Implementar
          finalizarProceso(proceso); // Finalizo el proceso
          // Esto no se si es asi pero bueno entiendo que funciona asi:
          conexionCPU->libre = true; // La CPU queda libre
          conexionCPU->pidEjecutando = -1; // No hay ningun proceso ejecutandose
          break;
        case DUMP_MEMORY:
          t_list* lista = recibir_paquete(conexionCPU->conexion); // Recibo la lista de procesos
          int pid = atoi(list_get(lista, 0)); // Obtengo el PID del proceso
          if(pedirDumpMemoria(pid)) { // TODO: Implementar, es bloqueante.
            // Caso contrario, se desbloquea normalmente pasando a READY. Que significa esto? paso de una el proceso a READY?
          }
          else {
            finalizarProceso(conseguirProcesoPorPID(pid)); // Finalizo el proceso
          }
          break;
        case IO:
          /* code */
          break;
        default:
          log_error(logger, "Operacion no reconocida: %d", codigoOperacion);
          break;
      }
  }
}

t_proceso* conseguirProcesoPorPID(int pid) {
  pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
  t_list* colaExec = dictionary_get(diccionarioColasDeEstados, ESTADO_EXEC);
  pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex
  t_proceso* proceso;
  // Busco el proceso en la cola de EXEC
  for(int i = 0; i < list_size(colaExec); i++) {
    proceso = list_get(colaExec, i);
    if(proceso->pcb->PID == pid) { // Si el PID coincide, lo devuelvo
      break;
    }
  }
  if(proceso == NULL) {
    log_error(logger, "No se encontro el proceso con PID %d", pid);
    return NULL;
  }
  return proceso; // Devuelvo el proceso
}

t_conexionCPU* encontrarCPULibre() { // Devuleve el socket o -1 en caso de que no encuentre
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todos los elementos del diccionario, es decir todas las conexiones dispatch.
  t_conexionCPU* conexionCPU = list_find(listaCPUs, estaLibre); // Busco la primera conexión CPU libre
  list_destroy(listaCPUs); // Destruyo la lista de conexiones CPU
  if(conexionCPU == NULL) {
    return NULL; // No hay CPU libres
  }
  return conexionCPU; // Devuelvo la conexión de la primera CPU libre.
}

bool estaLibre(void* conexionCPU) {
  t_conexionCPU* conexion = (t_conexionCPU*) conexionCPU; // Cast a la estructura de conexión CPU
  return conexion->libre; // Devuelvo si la conexión está libre
}
