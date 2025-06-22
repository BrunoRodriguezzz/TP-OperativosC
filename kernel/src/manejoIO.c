#include "manejoIO.h"

t_dictionary* dispositivosIO;  // declarado en manejoIo.h

void iniciar_manejoIo(void) {
    dispositivosIO = dictionary_create();
}

void registrarInstanciaIo(int fd_io, const char* id_io) {
    // duplicamos la clave para el dictionary
    char* key = strdup(id_io);
    t_dispositivo_io* dev = dictionary_get(dispositivosIO, key);
    if (!dev) {
        dev = malloc(sizeof(*dev));
        dev->instancias      = list_create();
        dev->cola_bloqueados = queue_create();
        dictionary_put(dispositivosIO, key, dev);
    } else {
        free(key);
    }

    t_instancia_io* inst = malloc(sizeof(*inst));
    inst->fd      = fd_io;
    inst->ocupado = false;
    list_add(dev->instancias, inst);

    // creamos un hilo para atender la instancia de I/O
    pthread_t tid;
    pthread_create(&tid, NULL, atenderInstanciaIo, inst);
    pthread_detach(tid);
}

void manejarSyscallIo(t_proceso* proceso, const char* id_io, int tiempo_ms) {
    t_dispositivo_io* dev = dictionary_get(dispositivosIO, (char*)id_io);
    if (!dev) {
        log_error(loggerKernel, "I/O \"%s\" no existe → finalizo PID %d",
                  id_io, proceso->pcb->PID);
        finalizarProceso(proceso);
        return;
    }

    // bloqueo y encolo
    bloquearProceso(proceso);
    queue_push(dev->cola_bloqueados, proceso);

    // intento despachar a instancia libre
    for (int i = 0; i < list_size(dev->instancias); i++) {
        t_instancia_io* inst = list_get(dev->instancias, i);
        if (!inst->ocupado) {
            inst->ocupado = true;
            t_pedido_io* pedido = crear_pedido_io(proceso->pcb->PID, tiempo_ms);
            enviar_pedido_io(pedido, inst->fd);
            destruir_pedido_io(pedido);
            return;
        }
    }
    // sino queda libre, proceso queda en cola_bloqueados
}

void* atenderInstanciaIo(void* arg) {
    t_instancia_io* inst = (t_instancia_io*)arg;
    int fd = inst->fd;

    while (true) {
        t_pedido_io* respuesta = recibir_pedido_io(fd);
        if (!respuesta) {
            log_error(loggerKernel, "I/O fd=%d desconectada", fd);
            close(fd);
            return NULL;
        }

        // 1) liberamos la instancia
        inst->ocupado = false;

        // 2) desbloqueamos el proceso
        int pid_ret = respuesta->PID;
        destruir_pedido_io(respuesta);
        t_proceso* p = conseguirProcesoPorPID(pid_ret);
        if (p) desbloquearProceso(p);

        // 3) buscamos lógicamente el dispositivo que contiene esta instancia
        t_dispositivo_io* dev = NULL;
        t_list* keys = dictionary_keys(dispositivosIO);
        for (int ki = 0; ki < list_size(keys) && !dev; ki++) {
            char* key = list_get(keys, ki);
            t_dispositivo_io* d = dictionary_get(dispositivosIO, key);
            for (int ji = 0; ji < list_size(d->instancias); ji++) {
                if (list_get(d->instancias, ji) == inst) {
                    dev = d;
                    break;
                }
            }
        }
        list_destroy(keys);

        // 4) si hay procesos esperando, despacho el siguiente
        if (dev && !queue_is_empty(dev->cola_bloqueados)) {
            t_proceso* next = queue_pop(dev->cola_bloqueados);
            inst->ocupado = true;
            int tiempo_ms = next->tiempos[IO];
            t_pedido_io* pedido = crear_pedido_io(next->pcb->PID, tiempo_ms);
            enviar_pedido_io(pedido, inst->fd);
            destruir_pedido_io(pedido);
        }
    }

    return NULL;
}
// -----------------------------------------Bloquear/Desbloquear-----------------------------------------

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
        pedirDumpMemoria(proceso->pcb->PID); // --> hay más espacio en memoria entonces hay que replanificar 
        sem_post(&habilitar_largo_plazo); // Avisamos al planificador a largo plazo que tiene que replanificar
    } else {
        // Loggeamos si el proceso ya se había despertado antes por I/O
        log_info(loggerKernel, "Proceso %d: timer expirado, pero ya no estaba en BLOCKED",
                 proceso->pcb->PID);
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