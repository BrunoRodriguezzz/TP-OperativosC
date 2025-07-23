#include <helpersPlanificacion.h>

int temporizadorID = 0; // Variable global para asignar IDs únicos a los temporizadores

t_proceso* conseguirProcesoPorPIDEstado(int pid, char* estado) {
  pthread_mutex_t* mutex = obtenerMutexPorEstado(estado); // Obtengo el mutex correspondiente al estado
  if (mutex == NULL) {
    log_error(loggerKernel, "No se pudo obtener el semáforo para el estado %s", estado);
    return NULL; // Si no se pudo obtener el mutex, devuelvo NULL
  }
  pthread_mutex_lock(mutex); // Bloqueo el mutex correspondiente al estado
  t_list* cola = dictionary_get(diccionarioColasDeEstados, estado);
  t_proceso* proceso = NULL;
  for(int i = 0; i < list_size(cola); i++) {
    proceso = list_get(cola, i);
    if(proceso == NULL || proceso->pcb == NULL) {
      log_error(loggerKernel, "Proceso o PCB nulo en la cola de estado %s, se remueve de la cola.", estado);
      list_remove(cola, i); // Remuevo el proceso nulo de la cola
    }
    else if(proceso->pcb->PID == pid) { // Si el PID coincide, lo devuelvo
      break;
    }
    proceso = NULL; // Si no coincide, sigo buscando
  }
  pthread_mutex_unlock(mutex); // Desbloqueo el mutex correspondiente al estado
  return proceso; // Devuelvo el proceso
}

// -----------------------------------------CPU DISPATCH-----------------------------------------

t_conexionCPU* encontrarCPULibre() { // Devuleve el socket o -1 en caso de que no encuentre
  pthread_mutex_lock(&lista_CPU);
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todos los elementos del diccionario, es decir todas las conexiones dispatch.
  t_conexionCPU* conexionCPU = list_find(listaCPUs, estaLibre); // Busco la primera conexión CPU libre
  pthread_mutex_unlock(&lista_CPU);
  list_destroy(listaCPUs); // Destruyo la lista de conexiones CPU
  return conexionCPU; // Devuelvo la conexión de la primera CPU libre.
}

t_conexionCPU* encontrarCpuPorPid(int PID) {
  pthread_mutex_lock(&lista_CPU);
  t_list* listaCPUs = dictionary_elements(conexionesCPUDispatch); // Obtengo todas las conexiones de CPU
  
  for(int i = 0; i < list_size(listaCPUs); i++) {
      t_conexionCPU* conexionCPU = list_get(listaCPUs, i); // Obtengo la conexion de la CPU
      if(conexionCPU->pidEjecutando == PID) { // Si el PID coincide, lo devuelvo
          pthread_mutex_unlock(&lista_CPU);
          list_destroy(listaCPUs); // Destruyo la lista de conexiones CPU
          return conexionCPU; // Devuelvo la conexion de la CPU encontrada
      }
  }
  pthread_mutex_unlock(&lista_CPU);
  list_destroy(listaCPUs); // Destruyo la lista de conexiones CPU
  log_error(loggerKernel, "No se encontro la CPU con PID %d", PID);
  return NULL; // No se encontro la CPU
}

// -----------------------------------------Rafagas y estimaciones-----------------------------------------
t_proceso* buscarIndiceConMayorEstimacion(t_list* colaExec) { // El mutex va por fuera de la función
  // El mutex se utiliza por fuera de esta función.
  if(list_is_empty(colaExec)) {
    log_warning(loggerKernel, "Cola de ejecución vacía");
    return NULL;
  }
  t_proceso* proceso = (t_proceso*) list_get_maximum(colaExec, maximoEstimacion);
  if(proceso->pcb->PID < 0) {
    log_error(loggerKernel, "El proceso tenia un PID inválido: %d", proceso->pcb->PID);
    finalizarProceso(proceso);
    return NULL;
  }
  return proceso;
}

void* maximoEstimacion(void* p1, void* p2) { // Se asume que todos los procesos que llegan están en EXEC.
  t_proceso* proceso1 = (t_proceso*) p1;
  t_proceso* proceso2 = (t_proceso*) p2;
  if(calcularEstimacionRestante(proceso1) > calcularEstimacionRestante(proceso2)) { // Proceso 1 tiene más estimación que el proceso 2
    return (void*) proceso1;
  }
  else {
    return (void*) proceso2;
  }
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
        temporal_destroy(proceso->temporizador);
        proceso->temporizador = temporal_create();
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

void enviarProcesoCpuEspecifica(t_proceso* proceso, t_conexionCPU* conexionCPU) {
  if(proceso == NULL || conexionCPU == NULL) { // Si entro acá estoy haciendo algo bastante mal
    log_warning(loggerKernel, "Se está intentando hacer un envío inválido.");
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

void* atenderCPU(void* arg) {
  t_conexionCPU* conexionCPU =  (t_conexionCPU*) arg; 
  sem_wait(&conexionCPU->semaforo); // Este wait es para que no pueda haber dos AtenderCPU al mismo tiempo.
  while (1) {
      int codigoOperacion = recibir_operacion(conexionCPU->conexion); // Recibo la operacion de la CPU
      switch (codigoOperacion) {
        case INIT_PROC: // Llega con dos paramtros: primero el nombre del archivo pseudocodigo y segundo el tamanio del proceso. 
          pthread_mutex_lock(&loggerMutex); // Bloqueo el logger para evitar problemas de concurrencia
          log_info(loggerKernel, "## (%d) - Solicitó syscall: INIT_PROC", conexionCPU->pidEjecutando); // LOG OBLIGATORIO
          pthread_mutex_unlock(&loggerMutex); // Desbloqueo el logger
          t_list* listaProceso = recibir_paquete(conexionCPU->conexion);
          char* rutaArchivo = list_get(listaProceso, 0); // Obtengo la ruta del archivo pseudocodigo
          int tamanio = *(int*) list_get(listaProceso, 1);
          crearProceso(rutaArchivo, tamanio);
          list_destroy_and_destroy_elements(listaProceso, free);
          break;
        case EXIT: // Nos llega sin parametros.
          pthread_mutex_lock(&loggerMutex); // Bloqueo el logger para evitar problemas de concurrencia
          log_info(loggerKernel, "## (%d) - Solicitó syscall: EXIT", conexionCPU->pidEjecutando); // LOG OBLIGATORIO
          pthread_mutex_unlock(&loggerMutex); // Desbloqueo el logger
          t_proceso* procesoExit = conseguirProcesoPorPIDEstado(conexionCPU->pidEjecutando, "EXEC"); 
          finalizarProceso(procesoExit); // Finalizo el proceso
          conexionCPU->libre = true; // La CPU queda libre
          conexionCPU->pidEjecutando = -1; // No hay ningun proceso ejecutandose
          sem_post(&CPU_disponible); // Aviso que la CPU esta libre. TODO: Revisar con desalojo -> cambia el semáforo.
          sem_post(&habilitar_corto_plazo_desalojo);
          sem_post(&conexionCPU->semaforo); // Desbloqueo el mutex de la CPU para que pueda atender otra interrupción.
          return NULL; // Salgo del hilo de la CPU, ya que el proceso finalizo.
        case DUMP_MEMORY: // Esta syscall bloqueará al proceso que la invocó
          pthread_mutex_lock(&loggerMutex); // Bloqueo el logger para evitar problemas de concurrencia
          log_info(loggerKernel, "## (%d) - Solicitó syscall: DUMP_MEMORY", conexionCPU->pidEjecutando); // LOG OBLIGATORIO
          pthread_mutex_unlock(&loggerMutex); // Desbloqueo el logger
          t_list* lista = recibir_paquete(conexionCPU->conexion); // Recibo la respuesta de la CPU, que es una lista con el PID del proceso.
          int pid = *(int*)list_get(lista, 0); // Obtengo el PID del proceso
          int pc = *(int*)list_get(lista, 1); // Obtengo el PC del proceso
          t_proceso* procesoDump = conseguirProcesoPorPIDEstado(pid, "EXEC"); // Consigo el proceso por el PID
          if(procesoDump == NULL) {
            log_error(loggerKernel, "No se encontro el proceso con PID %d para hacer dump de memoria", pid);
            list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos
            sem_post(&conexionCPU->semaforo); // Desbloqueo el mutex de la CPU para que pueda atender otra interrupción.
            return NULL; // Salgo del hilo de la CPU, ya que no se encontro el proceso.
          }
          actualizarEstimacion(procesoDump); // Actualizo la estimacion del proceso
          procesoDump->pcb->PC = pc; // Actualizo el PC del proceso
          bloquearProceso(procesoDump, conexionCPU); // Paso el proceso a BLOCKED 
          if(pedirDumpMemoria(pid)) { // Es bloqueante.
            desbloquearProceso(procesoDump); // Desbloqueo el proceso que estaba bloqueado por el dump de memoria
          }
          else {
            finalizarProceso(procesoDump); // Finalizo el proceso
          }
          list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos
          sem_post(&conexionCPU->semaforo); // Desbloqueo el mutex de la CPU para que pueda atender otra interrupción.
          return NULL;
        case IO:
          pthread_mutex_lock(&loggerMutex); // Bloqueo el logger para evitar problemas de concurrencia
          log_info(loggerKernel, "## (%d) - Solicitó syscall: IO", conexionCPU->pidEjecutando); // LOG OBLIGATORIO
          pthread_mutex_unlock(&loggerMutex); // Desbloqueo el logger

          // 1) Recibo los parámetros de la syscall
          t_list* args = recibir_paquete(conexionCPU->conexion);
          char* id_io = list_get(args, 0);
          int tiempo_ms = *(int*) list_get(args, 1);
          int pcIO = *(int*) list_get(args, 2);
          
          // 2) Obtengo el t_proceso que está ejecutando esta CPU
          t_proceso* procesoIO = conseguirProcesoPorPIDEstado(conexionCPU->pidEjecutando, "EXEC");
          if(procesoIO != NULL) {
            actualizarEstimacion(procesoIO); // Actualizo la estimacion del proceso
            bloquearProceso(procesoIO, conexionCPU); // Bloqueo el proceso que está ejecutando la CPU
            log_info(loggerKernel, "## (%d) - Proceso bloqueado por IO: %s", procesoIO->pcb->PID, id_io); // LOG OBLIGATORIO
  
            // 3) Delego toda la lógica de I/O al io_manager
            procesoIO->pcb->PC = pcIO; // Actualizo el PC del proceso con el que me llega de la CPU
            manejarSyscallIo(procesoIO, id_io, tiempo_ms, conexionCPU -> conexion);
          }
          list_destroy_and_destroy_elements(args, free);
          sem_post(&conexionCPU->semaforo); // Desbloqueo el mutex de la CPU para que pueda atender otra interrupción.
          return NULL; // Salgo del hilo de la CPU, ya que el proceso se bloqueó por I/O.
        case INTERRUPCION: // Cuando interrumpo a CPU Me manda un paquete para actualizarme el pc de ese proceso. Recibo PID y PC
          t_list* listaInterrupcion = recibir_paquete(conexionCPU->conexion); // Recibo la lista con el PID y el PC del proceso
          int pidInterrumpido = *(int*)list_get(listaInterrupcion, 0); // Obtengo el PID del proceso interrumpido
          int pcInterrumpido = *(int*)list_get(listaInterrupcion, 1); // Obtengo el PC del proceso inter
          t_proceso* procesoInterrumpido = conseguirProcesoPorPIDEstado(pidInterrumpido, "EXEC"); 
          
          if(procesoInterrumpido == NULL) {
            procesoInterrumpido = conseguirProcesoPorPIDEstado(pidInterrumpido, "READY"); 
          }
          else {
            procesoInterrumpido->pcb->PC = pcInterrumpido; // Actualizo el PC.
          }
          list_destroy_and_destroy_elements(listaInterrupcion, free);
          sem_post(&conexionCPU->semaforo); // Es doble porque avisa dos cosas: Que la interrupción se antendió --> se puede terminar el desalojo y que la CPU está libre.
          sem_post(&conexionCPU->semaforo); // Desbloqueo el mutex de la CPU para que pueda atender otra interrupción.
          return NULL;
        case -1: // Se desconecto --> EXPLOTO TODO
          conexionCPU->libre = false; // Por las dudas.
          // No hago POST, porque ya no hay más CPU. :(
          return NULL; // Salgo del hilo de la CPU, ya que se desconecto.
        case 0: // Para que no muestre más el log_error.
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

void enviarInterruptCPU(t_conexionCPU* cpu, op_code motivo) {
    log_info(loggerKernel, "## Enviando INTERRUPCION a CPU %s (PID %d)", cpu->identificador, cpu->pidEjecutando);
    pthread_mutex_lock(&lista_CPU_Interrupt); 
    int* pfd = dictionary_get(conexionesCPUInterrupt, cpu->identificador);
    if (!pfd) {
        log_error(loggerKernel, "No encontré interrupt_fd para CPU %s", cpu->identificador);
        pthread_mutex_unlock(&lista_CPU_Interrupt);
        return;
    }
    pthread_mutex_unlock(&lista_CPU_Interrupt);
    int fd_int = *pfd;

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = motivo;   
    int flag = 1;
    agregar_a_paquete(paquete, &flag, sizeof(flag));

    enviar_paquete(paquete, fd_int);
    eliminar_paquete(paquete);
}

//-----------------------------------------MEMORIA-----------------------------------------
bool pedirDumpMemoria(int pid) { 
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

  int cod_op = recibir_operacion(conexionMemoria); // Espero la respuesta de memoria
  if(cod_op != DUMP_MEMORY) {
    log_error(loggerKernel, "Error al recibir respuesta de memoria al solicitar dump: %d", cod_op);
    liberar_conexion(conexionMemoria); // Libero la conexion
    return false; // No se pudo realizar el dump de memoria
  }
  
  t_list* lista = recibir_paquete(conexionMemoria); // Recibo la lista con el PID y el PC del proceso
  int respuesta = *(int*) list_get(lista, 0); // Obtengo la respuesta de memoria
  liberar_conexion(conexionMemoria); // Libero la conexion
  list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos

  if (respuesta == -1) {
    log_error(loggerKernel, "No se pudo realizar el dump de memoria: %d", pid);
    return false; // No se pudo realizar el dump de memoria
  }  
  return true; 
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
    finalizarProceso(proceso); // Finalizo el proceso si no se pudo realizar el SWAP
    liberar_conexion(conexionMemoria); // Liberamos la conexion
    return; // No se pudo realizar el SWAP
  }
  liberar_conexion(conexionMemoria); // Liberamos la conexion
}

bool solicitarSwapOut(t_proceso* proceso) { // Es bloqueante.
  // Enviar a memoria el pedido de swap out
  int conexionMemoria = crearConexionMemoria();
  if (conexionMemoria == -1) {
      log_error(loggerKernel, "No se pudo conectar a la memoria para solicitar swap out");
      liberar_conexion(conexionMemoria); // Liberamos la conexion
      return false;
  }

  t_paquete* paquete = crear_paquete();
  paquete->codigo_operacion = SWAP_OUT;
  agregar_a_paquete(paquete, &proceso->pcb->PID, sizeof(int));
  enviar_paquete(paquete, conexionMemoria);
  eliminar_paquete(paquete);

  int codigoRespuesta = recibir_operacion(conexionMemoria);
  if(codigoRespuesta != SWAP_OUT) {
      log_error(loggerKernel, "Error al recibir respuesta de memoria al solicitar swap out: %d", codigoRespuesta);
      liberar_conexion(conexionMemoria); // Liberamos la conexion
      return false; // No se pudo realizar el swap out
  }
  
  t_list* lista = recibir_paquete(conexionMemoria); // Recibo la lista con el PID y el PC del proceso
  int respuesta = *(int*) list_get(lista, 0); // Obtengo la respuesta de memoria
  
  if (respuesta != 1) {
      log_error(loggerKernel, "No se pudo realizar el swap out del proceso %d. Respuesta: %d", proceso->pcb->PID, respuesta);
      list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos
      liberar_conexion(conexionMemoria); // Liberamos la conexion
      return false; // No se pudo realizar el swap out
  }

  list_destroy_and_destroy_elements(lista, free); // Libero la memoria de la lista y sus elementos
  liberar_conexion(conexionMemoria); // Liberamos la conexion
  return true;
}

// -----------------------------------------BLOQUEO / DESBLOQUEO-----------------------------------------

void bloquearProceso(t_proceso* proceso, t_conexionCPU* cpu) { //TODO: Revisar.
  // Entiendo que siempre que lo bloquea estaba en EXEC.

  // La cpu esta libre:
  cpu->libre = true; // La CPU queda libre
  cpu->pidEjecutando = -1; // No hay ningun proceso ejecutando
  sem_post(&CPU_disponible); // Aviso que la CPU esta libre. TODO: Revisar con desalojo -> cambia el semáforo.
  sem_post(&habilitar_corto_plazo_desalojo);

  pthread_mutex_lock(&cola_exec); // Bloqueo el mutex para la cola de EXEC
  t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC");
  bool result = list_remove_element(colaExec, proceso); // Intento remover de la lista el proceso de la cola de EXEC
  pthread_mutex_unlock(&cola_exec); // Desbloqueo el mutex

  if(result) { // El proceso estaba en EXEC
    pthread_mutex_lock(&cola_block); // Bloqueo el mutex para la cola de BLOCK
    t_list* colaBloqueados = dictionary_get(diccionarioColasDeEstados, "BLOCKED"); // Obtengo la lista de procesos bloqueados
    list_add(colaBloqueados, proceso); // Agrego el proceso a la cola de BLOCKED
    pthread_mutex_unlock(&cola_block); // Desbloqueo el mutex

    actualizarEstimacion(proceso); // Actualizo la estimación del proceso
    // Métricas y temporizador: EXEC → BLOCKED
    actualizarMetricas(EXEC, BLOCKED, proceso);

    pthread_mutex_lock(&temporizadorIDMutex); // Bloqueo el mutex para la variable global temporizadorID
    int id = temporizadorID;
    temporizadorID++; // Incremento el ID del temporizador para que sea único
    pthread_mutex_unlock(&temporizadorIDMutex); // Desbloqueo el mutex

    proceso->temporizadorActivo = id; // Asigno el ID del temporizador al proceso

    t_datos_temporizador* datosTemporizador = crearDatosTemporizador(proceso, id); // Creo los datos del temporizador con el proceso y el ID
    
    // Manejamos la lógica del temporizador con un hilo, para que no se quede bloqueado el hilo principal mientras esperamos el timeout y el kernel pueda seguir procesando
    pthread_t hiloTemp;
    int res = pthread_create(&hiloTemp, NULL, (void*) iniciarTemporizador, (void*) datosTemporizador);
    if (res != 0) {
        log_error(loggerKernel, "Error al crear hilo de temporizador para proceso %d (res=%d)", proceso->pcb->PID, res);
    } else {
        pthread_detach(hiloTemp);
    }
  } 
  else { // El proceso no estaba en EXEC -> PROBLEMA
    log_error(loggerKernel, "El proceso %d no estaba en la cola de EXEC", proceso->pcb->PID);
  }

}

void iniciarTemporizador(void* arg) { // Tiene que tener si o si un void* para que la entienda la pthreadAdd commentMore actions
    t_datos_temporizador* datos = (t_datos_temporizador*) arg; // Casteo a los datos del temporizador
    t_proceso* proceso = datos->proceso; // Obtengo el proceso
    int id = datos->idTemporizador; // Obtengo el ID del temporizador
    free(datos); // Libero la memoria de los datos del temporizador
    
    if (configKernel->tiempo_suspension > 0) {
      usleep(configKernel->tiempo_suspension); // Para dormir al proceso, si el config tiene el tiempo_suspension en ms tengo que pasarlo a microsegundo
    } 

    // Cuando termina hay que ver si el proceso sigue bloqueado, o si pasado ese tiempo ya cambio su estado
    bool sigueBloqueado = false;

    if(proceso->temporizadorActivo != id) { // Si el ID del temporizador no coincide, significa que el proceso ya no debe ser suspendido POR ESTE TEMPORIZADOR
      log_debug(loggerKernel, "Timer expirado, pero el temporizadorID no coincide.");
      return; // Salgo porque el proceso ya no está en BLOCKED
    }

    // 1) bloqueamos la cola de BLOCKED y verificamos si el proceso está o no
    pthread_mutex_lock(&cola_block);
      t_list* colaBloqueados = dictionary_get(diccionarioColasDeEstados, "BLOCKED");
      sigueBloqueado = list_remove_element(colaBloqueados, proceso); // Intentamos remover el proceso de la cola de BLOCKED
    pthread_mutex_unlock(&cola_block);

    if (sigueBloqueado) {
        // Pasamos a la cola de SUSP_BLOCKED 
        pthread_mutex_lock(&cola_susp_block);
          t_list* colaSuspBloqueados = dictionary_get(diccionarioColasDeEstados, "SUSPBLOCKED");
          list_add(colaSuspBloqueados, proceso);
        pthread_mutex_unlock(&cola_susp_block);

        // Actualizamos métricas de estado: BLOCKED → SUSP_BLOCKED
        actualizarMetricas(BLOCKED, SUSP_BLOCKED, proceso);

        // Le avisamos a memoria que tiene que swapear el proceso
        solicitarSWAP(proceso); // Le pedimos a memoria que haga el SWAP del proceso
        sem_post(&habilitar_largo_plazo); // Avisamos al planificador a largo plazo que tiene que replanificar
    } else {
        // Loggeamos si el proceso ya se había despertado antes por I/O
        // log_debug(loggerKernel, "Proceso %d: timer expirado, pero ya no estaba en BLOCKED", PID);
    }
}

void desbloquearProceso(t_proceso* proceso) { 
  /*
  Puede ocurrir dos cosas:
  - El proceso estaba en estado BLOCK (por una IO) y lo paso a READY.
  - El proceso estaba en estado SUSP_BLOCK (estuvo mucho tiempo en BLOCK) y lo paso a SUSP_READY.
  */

  proceso->temporizadorActivo = -1; // Reseteo el temporizador del proceso, ya que no lo tiene que suspender ESE TEMPORIZADOR.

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
      pasarSuspReady(proceso); // Si no se puede lo finalizo.
    }
    else { // No estaba en ninguna cola de bloqueados -> PROBLEMA
      log_error(loggerKernel, "El proceso %d no estaba en ninguna cola de bloqueados", proceso->pcb->PID);
    }
  }
}

// ------------------------------------------------ AUXILIARES ------------------------------------------------

pthread_mutex_t* obtenerMutexPorEstado(char* estado) {
  if (strcmp(estado, "NEW") == 0) {
      return &cola_new;
  } else if (strcmp(estado, "READY") == 0) {
      return &cola_ready;
  } else if (strcmp(estado, "EXEC") == 0) {
      return &cola_exec;
  } else if (strcmp(estado, "BLOCKED") == 0) {
      return &cola_block;
  } else if (strcmp(estado, "SUSPBLOCKED") == 0) {
      return &cola_susp_block;
  } else if (strcmp(estado, "SUSPREADY") == 0) {
      return &cola_SUSP_READY;
  } else if (strcmp(estado, "EXIT") == 0) {
      return &cola_exit;
  } else {
      log_error(loggerKernel, "Estado desconocido: %s", estado);
      return NULL; // Devuelve NULL si el estado no es válido
  }
}

void realizarDesalojo(t_proceso* candidatoDesalojo, t_proceso* nuevoProceso) {
  // Esta función se encarga de realizar el desalojo de un proceso en EXEC por otro que entra en READY.
  // Se crea un hilo para manejar el desalojo y se envía a la CPU correspondiente.
  
  t_datos_desalojo* datosDesalojo = malloc(sizeof(t_datos_desalojo)); // Reservo memoria para los datos del desalojo
  datosDesalojo->candidatoDesalojo = candidatoDesalojo; // Proceso que va a ser desalojado
  datosDesalojo->nuevoProceso = nuevoProceso; // Proceso que va a entrar en EXEC

  actualizarEstimacion(candidatoDesalojo);
  log_info(loggerKernel, "## (%d) - Proceso desalojado por SJF/SRT", candidatoDesalojo->pcb->PID); // LOG OBLIGATORIO

  pthread_mutex_lock(&cola_exec);
  t_list* colaExec = dictionary_get(diccionarioColasDeEstados, "EXEC"); // Obtengo la lista de procesos en EXEC
  list_remove_element(colaExec, candidatoDesalojo); // Elimino el candidato de la cola de EXEC
  list_add(colaExec, nuevoProceso); // Agrego el nuevo proceso a la cola de EXEC
  pthread_mutex_unlock(&cola_exec);

  pthread_mutex_lock(&cola_ready);
  t_list* colaReady = dictionary_get(diccionarioColasDeEstados, "READY"); // Obtengo la lista de procesos en READY
  list_remove_element(colaReady, nuevoProceso); // Elimino el nuevo proceso de la cola de READY
  list_add_sorted(colaReady, candidatoDesalojo, ordenEstimacion); // Agrego de forma ordenada el candidato a la cola READY
  pthread_mutex_unlock(&cola_ready);

  actualizarMetricas(EXEC, READY, candidatoDesalojo);
  actualizarMetricas(READY, EXEC, nuevoProceso);

  pthread_t hiloDesalojo;
  pthread_create(&hiloDesalojo, NULL, desalojar, (void*) datosDesalojo); // Creo el hilo para el desalojo
  pthread_detach(hiloDesalojo); // Destruyo el hilo al finalizar
}

void* desalojar(void* datosDesalojo) {
  t_datos_desalojo* desalojo = (t_datos_desalojo*) datosDesalojo; // Cast a la estructura de desalojo
  t_proceso* candidatoDesalojo = desalojo->candidatoDesalojo; // Proceso candidato al desalojo
  t_proceso* nuevoProceso = desalojo->nuevoProceso; // Proceso que va a entrar en EXEC
  
  t_conexionCPU* cpuInt = encontrarCpuPorPid(candidatoDesalojo->pcb->PID);
  if(cpuInt == NULL) {
    log_error(loggerKernel, "No se encontró la CPU para el proceso %d", candidatoDesalojo->pcb->PID);
    free(datosDesalojo); // Libero la memoria reservada para los datos del desalojo
    return NULL; // No se encontró la CPU, no puedo continuar con el desalojo
  }
  enviarInterruptCPU(cpuInt, INTERRUPCION); 

  sem_wait(&cpuInt->semaforo); // Espero a que la CPU termine de atender la interrupción.

  enviarProcesoCpuEspecifica(nuevoProceso, cpuInt);
  free(datosDesalojo); // Libero la memoria reservada para los datos del desalojo
  return NULL;
}

t_datos_temporizador* crearDatosTemporizador(t_proceso* p, int t) {
  t_datos_temporizador* datos = malloc(sizeof(t_datos_temporizador)); // Reservo memoria para los datos del temporizador
  datos->proceso = p; // Asigno el PID del proceso
  datos->idTemporizador = t; // Asigno el tiempo del temporizador
  return datos; // Devuelvo los datos del temporizador
}