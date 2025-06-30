#include <helpersPlanificacion.h>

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
    proceso = NULL; // Si no coincide, sigo buscando
  }
  if(proceso == NULL) {
    log_error(loggerKernel, "No se encontro el proceso con PID %d", pid);
  }
  return proceso; // Devuelvo el proceso
}

// -----------------------------------------CPU DISPATCH-----------------------------------------

t_conexionCPU* encontrarCPULibre() { // Devuleve el socket o -1 en caso de que no encuentre
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todos los elementos del diccionario, es decir todas las conexiones dispatch.
  t_conexionCPU* conexionCPU = list_find(listaCPUs, estaLibre); // Busco la primera conexión CPU libre
  log_debug(loggerKernel, "Encontre una CPU libre: %d", conexionCPU->conexion);
  // TODO: No se si es necesario liberar la lista, me parece que me da los mismos punteros de conexiones que el diccionario.
  return conexionCPU; // Devuelvo la conexión de la primera CPU libre.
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

// -----------------------------------------Rafagas y estimaciones-----------------------------------------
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
    if(proceso->tiempos[EXEC] == 0) { // Si es la primera vez que entra a EXEC -> no tengo estimacion previa
        proceso->estimacion = configKernel->estimacionInicial; // Le asigno la estimacion inicial
    }
    else { // Actualizo la estimacion con la formula de SJF
        proceso->estimacion = (configKernel->alfa * temporal_gettime(proceso->temporizador)) + ((1 - configKernel->alfa) * proceso->estimacion);
        // TODO: Este temporizador deberia reiniciarse, pero no si se hace acá. Hay q decidir.
    }
}

// -----------------------------------------Comunicación con CPU-----------------------------------------

void enviarProcesoACPU(t_proceso* proceso) {
  // No es necesario chequear si hay CPU libres, ya que el semaforo CPU_disponible ya lo chequeo. Esto es para Sin Desalojo.
  t_conexionCPU* conexionCPU = encontrarCPULibre(); 
  if(conexionCPU == NULL) {
    log_error(loggerKernel, "No hay CPU libres para enviar el proceso %d", proceso->pcb->PID);
  }
  else {
    conexionCPU->libre = false; // La CPU ya no esta libre, porque le voy a enviar un proceso.
    conexionCPU->pidEjecutando = proceso->pcb->PID; // Le asigno el PID del proceso que va a ejecutar.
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
          int tamanio = *(int*) list_get(listaProceso, 1); // TODO: Esta parte puede estar mal.
          crearProceso(rutaArchivo, tamanio);
          list_destroy_and_destroy_elements(listaProceso, free); // ! Puede traernos problemas si se libera el nombre del archivo.
          // TODO: Como inmediatamente vuelve a ejecutar tenemos dos opciones: No hacer nada (si CPU no se bloquea) o avisarle a memoria que ya no tiene que esperar (o mandarle el mismo proceso). Resolver cuando se implmente en CPU.
          break;
        case EXIT: // Nos llega sin parametros.
          t_proceso* procesoExit = conseguirProcesoPorPID(conexionCPU->pidEjecutando); 
          finalizarProceso(procesoExit); // Finalizo el proceso
          // Esto no se si es asi pero bueno entiendo que funciona asi:
          conexionCPU->libre = true; // La CPU queda libre
          conexionCPU->pidEjecutando = -1; // No hay ningun proceso ejecutandose
          sem_post(&CPU_disponible); // Aviso que la CPU esta libre. TODO: Revisar con desalojo -> cambia el semáforo.
          return NULL; // Salgo del hilo de la CPU, ya que el proceso finalizo.
        case DUMP_MEMORY: // Esta syscall bloqueará al proceso que la invocó
          t_list* lista = recibir_paquete(conexionCPU->conexion); // Recibo la respuesta de la CPU, que es una lista con el PID del proceso.
          int pid = *(int*)list_get(lista, 0); // Obtengo el PID del proceso
          int pc = *(int*)list_get(lista, 1); // Obtengo el PC del proceso
          log_debug(loggerKernel, "me llego el pid %d y el pc %d", pid, pc);
          t_proceso* procesoDump = conseguirProcesoPorPID(pid); // Consigo el proceso por el PID
          procesoDump->pcb->PC = pc; // Actualizo el PC del proceso
          bloquearProceso(procesoDump, conexionCPU); // Paso el proceso a BLOCKED 
          if(pedirDumpMemoria(pid)) { // Es bloqueante.
            desbloquearProceso(procesoDump); // Desbloqueo el proceso que estaba bloqueado por el dump de memoria
          }
          else {
            finalizarProceso(procesoDump); // Finalizo el proceso
          }
          list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos
          break;
        case IO:
          // 1) Recibo los parámetros de la syscall
          t_list* args = recibir_paquete(conexionCPU->conexion);
          char* id_io    = list_get(args, 0);
          int   tiempo_ms = atoi(list_get(args, 1));
          list_destroy_and_destroy_elements(args, free);

          // 2) Obtengo el t_proceso que está ejecutando esta CPU
          t_proceso* proceso = conseguirProcesoPorPID(conexionCPU->pidEjecutando);

          // 3) Delego toda la lógica de I/O al io_manager
          manejarSyscallIo(proceso, id_io, tiempo_ms, conexionCPU -> conexion);
          break;
        case INTERRUPCION: // Cuando interrumpo a CPU Me manda un paquete para actualizarme el pc de ese proceso. Recibo PID y PC
          t_list* listaInterrupcion = recibir_paquete(conexionCPU->conexion); // Recibo la lista con el PID y el PC del proceso
          int pidInterrumpido = *(int*)list_get(listaInterrupcion, 0); // Obtengo el PID del proceso interrumpido
          int pcInterrumpido = *(int*)list_get(listaInterrupcion, 1); // Obtengo el PC del proceso inter
          t_proceso* procesoInterrumpido = conseguirProcesoPorPID(pidInterrumpido); // Consigo el proceso por el PID
          if(procesoInterrumpido == NULL) {
            log_error(loggerKernel, "No se encontro el proceso con PID %d para interrumpir", pidInterrumpido);
          }
          else {
            procesoInterrumpido->pcb->PC = pcInterrumpido; // Actualizo el PC.
          }
          list_destroy_and_destroy_elements(listaInterrupcion, free);
          break;
        default: {
          log_error(loggerKernel, "Operación desconocida: %d", codigoOperacion);
          break;
        }
      }
  }
}

bool estaLibre(void* conexionCPU) {
  t_conexionCPU* conexion = (t_conexionCPU*) conexionCPU; // Cast a la estructura de conexión CPU
  return conexion->libre; // Devuelvo si la conexión está libre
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

//-----------------------------------------MEMORIA-----------------------------------------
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

// -----------------------------------------BLOQUEO / DESBLOQUEO-----------------------------------------

void bloquearProceso(t_proceso* proceso, t_conexionCPU* cpu) { //TODO: Revisar.
  // Entiendo que siempre que lo bloquea estaba en EXEC.

  // La cpu esta libre:
  cpu->libre = true; // La CPU queda libre
  cpu->pidEjecutando = -1; // No hay ningun proceso ejecutando
  sem_post(&CPU_disponible); // Aviso que la CPU esta libre. TODO: Revisar con desalojo -> cambia el semáforo.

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
    int res = pthread_create(&hiloTemp, NULL, (void*) iniciarTemporizador, (void*) &proceso->pcb->PID);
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
    int PID = *(int*) arg; // Lo casteo para que lo entienda como un proceso
    int tiempo_ms = configKernel->tiempo_suspension;  // por ejemplo: 4500 ms
    
    
    if (tiempo_ms > 0) {
        usleep((useconds_t)tiempo_ms * 1000ULL); // Para dormir al proceso, si el config tiene el tiempo_suspension en ms tengo que pasarlo a microsegundo
    } 

    // Cuando termina hay que ver si el proceso sigue bloqueado, o si pasado ese tiempo ya cambio su estado
    bool sigueBloqueado = false;

    // 1) bloqueamos la cola de BLOCKED y verificamos si el proceso está o no
    pthread_mutex_lock(&cola_block);
      t_list* colaBloqueados = dictionary_get(diccionarioColasDeEstados, "BLOCKED");
      t_proceso* proceso;
      // Recorremos la lista para ver si está todavía:
      for (int i = 0; i < list_size(colaBloqueados); i++) {
          proceso = list_get(colaBloqueados, i);
          if (proceso != NULL && proceso->pcb->PID == PID) {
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
          t_list* colaSuspBloqueados = dictionary_get(diccionarioColasDeEstados, "SUSPBLOCKED");
          list_add(colaSuspBloqueados, proceso);
        pthread_mutex_unlock(&cola_susp_block);

        // Actualizamos métricas de estado: BLOCKED → SUSP_BLOCKED
        actualizarMetricas(BLOCKED, SUSP_BLOCKED, proceso);
        
        // Log para debug:
        log_info(loggerKernel, "Proceso %d: timer expirado, pasó a SUSP_BLOCKED",
                 proceso->pcb->PID);

        // Le avisamos a memoria que tiene que swapear el proceso
        pedirDumpMemoria(proceso->pcb->PID); // --> hay más espacio en memoria entonces hay que replanificar 
        sem_post(&habilitar_largo_plazo); // Avisamos al planificador a largo plazo que tiene que replanificar
    } else {
        // Loggeamos si el proceso ya se había despertado antes por I/O
        log_info(loggerKernel, "Proceso %d: timer expirado, pero ya no estaba en BLOCKED",
                 PID);
    }

    // Liberamos memoria si habíamos alocado algo para el hilo (en este ejemplo, no asignamos nada extra).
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