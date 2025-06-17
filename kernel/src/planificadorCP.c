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
              t_conexionCPU* cpuInt = encontrarCpuPorPid(candidato->pcb->PID);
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

t_conexionCPU* encontrarCpuPorPid(int PID) {
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todas las conexiones de CPU
  
  for(int i = 0; i < list_size(listaCPUs); i++) {
      t_conexionCPU* conexionCPU = list_get(listaCPUs, i); // Obtengo la conexion de la CPU
      if(conexionCPU->pidEjecutando == PID) { // Si el PID coincide, lo devuelvo
          list_destroy(listaCPUs); // Destruyo la lista de conexiones CPU
          return conexionCPU; // Devuelvo la conexion de la CPU encontrada
      }
  }

  list_destroy(listaCPUs); // Destruyo la lista de conexiones CPU
  log_error(loggerKernel, "No se encontro la CPU con PID %d", PID);
  return NULL; // No se encontro la CPU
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

void enviarInterruptCPU(t_conexionCPU* cpu, int motivo) {
    if (cpu == NULL) {
        log_error(loggerKernel,
                  "[Interrupt] cpu es NULL, no se puede interrumpir");
        return;
    }

    // Busco la conexion de interrupt de esa CPU
    int conexionInterrupt = (int)(intptr_t)dictionary_get(conexionesCPUInterrupt, cpu->identificador);
    send(conexionInterrupt, &motivo, sizeof(motivo), 0);
}

int64_t calcularEstimacionRestante(t_proceso* proceso) { // Calcula lo que le quedaría por ejecutar al proceso. NO TIENE EFECTO
    int64_t tiempoEjecutado = temporal_gettime(proceso->temporizador);
    return proceso->estimacion - tiempoEjecutado;
}

void actualizarEstimacion(t_proceso* proceso) {
    if(proceso->tiempos[EXEC] == 0) { // Si es la primera vez que entra a EXEC -> no tengo estimacion previa
        proceso->estimacion = configKernel->estimacionInicial; // Le asigno la estimacion inicial
    }
    else { // Actualizo la estimacion con la formula de SJF
        proceso->estimacion = (configKernel->alfa * temporal_gettime(proceso->temporizador)) + ((1 - configKernel->alfa) * proceso->estimacion);
        // TODO: Este temporizador deberia reiniciarse, pero no si se hace acá. Hay q decidir.
    }
}

void* planificadorCortoPlazo() {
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

void enviarProcesoACPU(t_proceso* proceso) {
  // No es necesario chequear si hay CPU libres, ya que el semaforo CPU_disponible ya lo chequeo. Esto es para Sin Desalojo.
  t_conexionCPU* conexionCPU = encontrarCPULibre(); 
  if(conexionCPU == NULL) {
    log_error(loggerKernel, "No hay CPU libres para enviar el proceso %d", proceso->pcb->PID);
  }
  else {
    conexionCPU->libre = false; // La CPU ya no esta libre, porque le voy a enviar un proceso.
    log_debug(loggerKernel, "Enviando proceso %d a la CPU %d", proceso->pcb->PID, conexionCPU->conexion);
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
          t_list* listaProceso = recibir_paquete(conexionCPU->conexion); // TODO: Ver como nos lo manda memoria
          char* rutaArchivo = list_get(listaProceso, 0); // Obtengo la ruta del archivo pseudocodigo
          int tamanio = atoi(list_get(listaProceso, 1)); // TODO: Esta parte puede estar mal.
          crearProceso(rutaArchivo, tamanio);
          list_destroy_and_destroy_elements(listaProceso, free); // ! Puede traernos problemas si se libera el nombre del arhivo.
          // TODO: Como inmediatamente vuelve a ejecutar tenemos dos opciones: No hacer nada (si CPU no se bloquea) o avisarle a memoria que ya no tiene que esperar (o mandarle el mismo proceso). Resolver cuando se implmente en CPU.
          break;
        case EXIT: // Nos llega sin parametros.
          t_proceso* proceso = conseguirProcesoPorPID(conexionCPU->pidEjecutando); 
          finalizarProceso(proceso); // Finalizo el proceso
          // Esto no se si es asi pero bueno entiendo que funciona asi:
          conexionCPU->libre = true; // La CPU queda libre
          conexionCPU->pidEjecutando = -1; // No hay ningun proceso ejecutandose
          return NULL; // Salgo del hilo de la CPU, ya que el proceso finalizo.
        case DUMP_MEMORY: // Esta syscall bloqueará al proceso que la invocó
          t_list* lista = recibir_paquete(conexionCPU->conexion); // Recibo la respuesta de la CPU, que es una lista con el PID del proceso.
          int pid = atoi(list_get(lista, 0)); // Obtengo el PID del proceso
          t_proceso* procesoDump = conseguirProcesoPorPID(pid); // Consigo el proceso por el PID
          bloquearProceso(procesoDump); // Paso el proceso a BLOCKED 
          if(pedirDumpMemoria(pid)) { // Es bloqueante.
            desbloquearProceso(procesoDump); // Desbloqueo el proceso que estaba bloqueado por el dump de memoria
          }
          else {
            finalizarProceso(procesoDump); // Finalizo el proceso
          }
          list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos
          break;
        case IO: // Recibe dos parametros: el identificador de la IO y el tiempo de uso.
          t_list* listaIO = recibir_paquete(conexionCPU->conexion); // Recibo la lista con los datos.
          // TODO revisar el orden en el que me llega la info.
          char* identificadorIO = list_get(listaIO, 0); // Obtengo el identificador de la IO
          int64_t tiempo = atoi(list_get(listaIO, 1)); // Obtengo el tiempo de la IO

          // if(dictionary_has_key(conexionesIO, identificadorIO)) { // Esta IO Existe
          //   t_proceso* proceso = conseguirProcesoPorPID(conexionCPU->pidEjecutando); // Consigo el proceso que se esta ejecutando
          //   pthread_mutex_lock(&cola_conexionesIO); // Bloqueo el mutex para las conexiones IO
          //   t_list* lista = dictionary_get(conexionesIO, identificadorIO); // Consigo la cola de IO
          //   pthread_mutex_unlock(&cola_conexionesIO); // Desbloqueo el mutex
          //   t_queue* colaIO = encontrarIOLibre(lista); // TODO: Implementar. Encuentro la IO libre.
          //   queve_push(colaIO, proceso); // TODO: Implementar semáforos. No reconoce bien la funcion.
          //   bloquearProceso(proceso); 
          // }
          // else {
          //   log_debug(loggerKernel, "La IO: %s no existe", identificadorIO);
          //   finalizarProceso(conseguirProcesoPorPID(conexionCPU->pidEjecutando)); // Finalizo el proceso
          // }
          break;
        default:
          break;
      }
  }
}

bool pedirDumpMemoria(int pid) { // TODO: Implementar
  int conexionMemoria = crearConexionMemoria();
  if(conexionMemoria == -1) {
    log_error(loggerKernel, "No se pudo conectar a la memoria");
    return false;
  }
  t_paquete* paquete = crear_paquete();
  paquete->codigo_operacion = DUMP_MEMORY;
  agregar_a_paquete(paquete, &pid, sizeof(int)); // Agrego el PID al paquete
  enviar_paquete(paquete, conexionMemoria); // Envio el paquete a memoria
  eliminar_paquete(paquete); // Elimino el paquete
  int respuesta;
  recv(conexionMemoria, &respuesta, sizeof(int), 0); // Espero la respuesta de memoria
  liberar_conexion(conexionMemoria); // Libero la conexion
  if (respuesta == -1) {
    log_error(loggerKernel, "No se pudo realizar el dump de memoria: %d", pid);
    return false; // No se pudo realizar el dump de memoria
  }  
  return true; 
}

t_proceso* conseguirProcesoPorPID(int pid) {
  pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
  t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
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
    log_error(loggerKernel, "No se encontro el proceso con PID %d", pid);
    return NULL;
  }
  return proceso; // Devuelvo el proceso
}

t_conexionCPU* encontrarCPULibre() { // Devuleve el socket o -1 en caso de que no encuentre
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todos los elementos del diccionario, es decir todas las conexiones dispatch.
  t_conexionCPU* conexionCPU = list_find(listaCPUs, estaLibre); // Busco la primera conexión CPU libre
  log_debug(loggerKernel, "Encontre una CPU libre: %d", conexionCPU->conexion);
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

void* atenderIO(void* arg) { // Recibe un socket de IO y lo atiende
  t_atenderIO* cliente = (t_atenderIO*) arg; // Lo casteo como INT

  //Primero conseguir la IO ---- El chequeo de si tenemos una IO con ese identificador se hace antes de llamar a esta función.
  t_list* listaDeConexionesDeEsaIO = dictionary_get(conexionesIO, cliente->identificador); // Obtengo la lista de conexiones de esa IO
  t_IO* conexionIO = list_get(listaDeConexionesDeEsaIO, cliente->posicion); // Obtengo la conexion IO de la lista

  int respuesta;
  if (recv(cliente->cliente_fd, &respuesta, sizeof(int), 0) <= 0) { // Se desconectó la IO
      log_error(loggerKernel, "IO desconectada");
      close(cliente->cliente_fd);
      list_remove_and_destroy_element(listaDeConexionesDeEsaIO, cliente->posicion, destruirIO); // Elimino la conexion de la lista
      if(list_is_empty(listaDeConexionesDeEsaIO)) { // Si la lista de conexiones de esa IO está vacía, elimino la IO del diccionario
        pthread_mutex_lock(&cola_conexionesIO); // Bloqueo el mutex para las conexiones IO
        dictionary_remove(conexionesIO, cliente->identificador);
        pthread_mutex_unlock(&cola_conexionesIO); // Desbloqueo el mutex
      }

      log_debug(loggerKernel, "Se elimino la conexion IO con identificador %s y posicion %d", cliente->identificador, cliente->posicion);

      //Se elimina el proceso que estaba ejecutando en la IO.
      finalizarProceso(conseguirProcesoPorPID(conexionIO->pidEjecutando)); // Finalizo el proceso que estaba ejecutando la IO
  }
  else {
    conexionIO->libre = true; // La IO queda libre
    conexionIO->pidEjecutando = -1; // No hay ningun proceso ejecutandose en la IO
    log_debug(loggerKernel, "IO %s queda libre", cliente->identificador);

    // Hay que mover el proceso de BLOCK a READY o SUSP_BLOCK a SUSP_READY
    desbloquearProceso(conseguirProcesoPorPID(conexionIO->pidEjecutando)); // Desbloqueo el proceso que estaba ejecutando la IO
  }

  return NULL;
}

void destruirIO(void* io) { // Destruye la conexion IO
  t_IO* conexionIO = (t_IO*) io;
  queue_destroy(conexionIO->colaIO); // Destruyo la cola de procesos
  free(conexionIO); // Libero la memoria de la conexion IO
}

void desbloquearProceso(t_proceso* proceso) { 
  /*
  Puede ocurrir dos cosas:
  - El proceso estaba en estado BLOCK (por una IO) y lo paso a READY.
  - El proceso estaba en estado SUSP_BLOCK (estuvo mucho tiempo en BLOCK) y lo paso a SUSP_READY.
  */

  pthread_mutex_lock(&cola_block); // Bloqueo el mutex para la cola de BLOCK
  t_list* colaBloqueados = dictionary_get(diccionarioColasDeEstados, "BLOCKED"); //Obtengo la lista de procesos bloqueados
  bool result = list_remove_element(colaBloqueados, proceso); // Intento remover de la lista el proceso de la cola de bloqueados
  pthread_mutex_unlock(&cola_block); // Desbloqueo el mutex

  if(result) { // Estaba en BLOCKED -> Tengo que pasarlo de Blocked a Ready
    pasarProcesoAReady(proceso, BLOCKED); // Lo paso a READY
  } 
  else { // Estaba en SUSP_BLOCKED -> Tengo que pasarlo de SUSP_BLOCKED a SUSP_READY
    pthread_mutex_lock(&cola_susp_block); // Bloqueo el mutex para la cola de SUSP_BLOCKED
    t_list* colaSuspBloqueados = dictionary_get(diccionarioColasDeEstados, "SUSPBLOCKED"); // Obtengo la lista de procesos suspendidos bloqueados
    result = list_remove_element(colaSuspBloqueados, proceso); // Remuevo el proceso de la lista de procesos suspendidos bloqueados
    pthread_mutex_unlock(&cola_susp_block); // Desbloqueo el mutex

    if(result) { // El proceso SI estaba en la cola de SUSP_BLOCKED
      pasarProcesoAReady(proceso, SUSP_BLOCKED); // TODO: Está mal tiene que pasar a SUSP_READY
    }
    else { // No estaba en ninguna cola de bloqueados -> PROBLEMA
      log_error(loggerKernel, "El proceso %d no estaba en ninguna cola de bloqueados", proceso->pcb->PID);
    }
  }

  //solicitarDebloqueoMemoria(proceso); // TODO: Implementar.
}

void bloquearProceso(t_proceso* proceso) { //TODO: Revisar.
  // Entiendo que siempre que lo bloquea estaba en EXEC.

  pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
  t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
  bool result = list_remove_element(colaExec, proceso); // Intento remover de la lista el proceso de la cola de EXEC
  pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex

  if(result) { // El proceso estaba en EXEC
    pthread_mutex_lock(&cola_block); // Bloqueo el mutex para la cola de BLOCK
    t_list* colaBloqueados = dictionary_get(diccionarioColasDeEstados, "BLOCKED"); // Obtengo la lista de procesos bloqueados
    list_add(colaBloqueados, proceso); // Agrego el proceso a la cola de BLOCKED
    pthread_mutex_unlock(&cola_block); // Desbloqueo el mutex

    // Métricas y temporizador: EXEC → BLOCKED
    actualizarMetricas(EXEC, BLOCKED, proceso);
    
    // Manejamos la lógica del temporizador con un hilo, para que no se quede bloqueado el hilo principal mientras esperamos el timeout y el kernel pueda seguir procesando
    pthread_t hiloTemp;
    int res = pthread_create(&hiloTemp, NULL, (void*) iniciarTemporizador, (void*) proceso);
    if (res != 0) {
        log_error(loggerKernel,
            "Error al crear hilo de temporizador para proceso %d (res=%d)",
            proceso->pcb->PID, res);
    } else {
        pthread_detach(hiloTemp);
        log_debug(loggerKernel,
            "Hilo temporizador lanzado para proceso %d, tiempo=%d ms",
            proceso->pcb->PID, configKernel->tiempo_suspension);
    }
  } 
  else { // El proceso no estaba en EXEC -> PROBLEMA
    log_error(loggerKernel, "El proceso %d no estaba en la cola de EXEC", proceso->pcb->PID);
  }

}

void iniciarTemporizador(void* arg) { // Tiene que tener si o si un void* para que la entienda la pthreadAdd commentMore actions
  t_proceso* proceso = (t_proceso*) arg; // Lo casteo para que lo entienda como un proceso
    int tiempo_ms = configKernel->tiempo_suspension;  // por ejemplo: 4500 ms
    
    
    if (tiempo_ms > 0) {
        usleep((useconds_t)tiempo_ms * 1000ULL); // Para dormir al proceso, si el config tiene el tiempo_suspension en ms tengo que pasarlo a microsegundo
    } 

    // Cuando termina hay que ver si el proceso sigue bloqueado, o si pasado ese tiempo ya cambio su estado
    bool sigueBloqueado = false;

    // 1) bloqueamos la cola de BLOCKED y verificamos si el proceso está o no
    pthread_mutex_lock(&cola_block);
      t_list* colaBloqueados = dictionary_get(diccionarioColasDeEstados, "BLOCKED");
      // Recorremos la lista para ver si está todavía:
      for (int i = 0; i < list_size(colaBloqueados); i++) {
          t_proceso* p = list_get(colaBloqueados, i);
          if (p->pcb->PID == proceso->pcb->PID) {
              sigueBloqueado = true;
              break;
          }
      }
    pthread_mutex_unlock(&cola_block);

    if (sigueBloqueado) {
        // Lo sacamos de BLOCKED y lo agregamos a SUSP_BLOCKED:
        pthread_mutex_lock(&cola_block);
          for (int i = 0; i < list_size(colaBloqueados); i++) {
            t_proceso* p = list_get(colaBloqueados, i);
            if (p->pcb->PID == proceso->pcb->PID) {
             // Removemos en la posición i y salimos del loop
            list_remove(colaBloqueados, i);
            }
            break; 
          }
        pthread_mutex_unlock(&cola_block);

        // Pasamos a la cola de SUSP_BLOCKED 
        pthread_mutex_lock(&cola_susp_block);
          t_list* colaSuspBloqueados = dictionary_get(diccionarioColasDeEstados, "SUSP_BLOCKED");
          list_add(colaSuspBloqueados, proceso);
        pthread_mutex_unlock(&cola_susp_block);

        // Actualizamos métricas de estado: BLOCKED → SUSP_BLOCKED
        actualizarMetricas(BLOCKED, SUSP_BLOCKED, proceso);
        
        // Log para debug:
        log_info(loggerKernel, "Proceso %d: timer expirado, pasó a SUSP_BLOCKED",
                 proceso->pcb->PID);

        // Le avisamos a memoria que tiene que swapear el proceso
        solicitarSWAP(proceso); // --> hay más espacio en memoria entonces hay que replanificar 
        sem_post(&habilitar_largo_plazo); // Avisamos al planificador a largo plazo que tiene que replanificar
    } else {
        // Loggeamos si el proceso ya se había despertado antes por I/O
        log_info(loggerKernel, "Proceso %d: timer expirado, pero ya no estaba en BLOCKED",
                 proceso->pcb->PID);
    }

    // Liberamos memoria si habíamos alocado algo para el hilo (en este ejemplo, no asignamos nada extra).
}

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