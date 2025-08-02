#include "manejoIO.h"

t_dictionary* dispositivosIO;  // declarado en manejoIo.h

void free_dispositivo_io(void* v) {
    t_dispositivo_io* d = (t_dispositivo_io*) v;
    list_destroy_and_destroy_elements(d->instancias, free);
    queue_destroy_and_destroy_elements(d->cola_bloqueados, (void(*)(void*))destruir_pedido_io);
    free(d->id_io);
    free(d);
}

void iniciar_manejoIo(void) {
    dispositivosIO = dictionary_create();
}

void finalizar_manejoIo(void) { //TODO: revisar desde donde tengo que llamarla
    dictionary_destroy_and_destroy_elements(dispositivosIO, free_dispositivo_io);
}

void registrarInstanciaIo(int fd_io, const char* id_io) {
    // duplicamos la clave para el dictionary
    char* key = strdup(id_io);
    
    pthread_mutex_lock(&diccionarioDispositivosIO);
    t_dispositivo_io* dev = dictionary_get(dispositivosIO, key);
    if (!dev) { // No estaba en el diccionario --> Hay que crearla y agregarla --> No tiene pedidos pendientes.
        dev = malloc(sizeof(*dev));
        dev->instancias = list_create();
        dev->cola_bloqueados = queue_create();
        dev->id_io = strdup(id_io); 
        pthread_mutex_init(&dev->mutexColaBloqueados, NULL);  
        pthread_mutex_init(&dev->mutexInstancias, NULL);     
        dictionary_put(dispositivosIO, dev->id_io, dev);
    }
    pthread_mutex_unlock(&diccionarioDispositivosIO);

    // creamos la instancia y le asignamos el dispositivo
    t_instancia_io* inst = malloc(sizeof(*inst));
    inst->fd = fd_io;
    inst->ocupado = false;
    inst->dispositivo = dev;         

    // la agregamos a la lista de instancias de este dispositivo
    pthread_mutex_lock(&dev->mutexInstancias);
    list_add(dev->instancias, inst);
    pthread_mutex_unlock(&dev->mutexInstancias);

    free(key); // liberamos la clave duplicada
    // hilo para atender la instancia de I/O
    pthread_t tid;
    pthread_create(&tid, NULL, atenderInstanciaIo, inst);
    pthread_detach(tid);

    // Esta instancia podría tener procesos encolados que no fueron procesados
    pthread_mutex_lock(&dev->mutexColaBloqueados);
    if(!queue_is_empty(dev->cola_bloqueados)) { // Hay elementos sin procesar aún
        t_pedido_io* pedido = queue_pop(dev->cola_bloqueados);
        inst->ocupado = true; // La instancia ahora está ocupada
        inst->pid_actual = pedido->PID; // Asignamos el PID del proceso que se va a atender
        enviar_pedido_io(pedido, inst->fd); // Enviamos el pedido a la instancia de I/O
        destruir_pedido_io(pedido); // Liberamos el pedido
    }
    pthread_mutex_unlock(&dev->mutexColaBloqueados);
}

void manejarSyscallIo(t_proceso* proc, const char* id_io, int t_ms, int sock_cpu) {
    pthread_mutex_lock(&diccionarioDispositivosIO);
    t_dispositivo_io* dev = dictionary_get(dispositivosIO, (char*) id_io);
    pthread_mutex_unlock(&diccionarioDispositivosIO);
    if (!dev) { 
        log_error(loggerKernel, "Dispositivo de I/O '%s' no registrado", id_io);
        finalizarProceso(proc);
        return;
     }

    // 1) armo el pedido y lo encolo
    pthread_mutex_lock(&dev->mutexColaBloqueados);
    t_pedido_io* pedido = crear_pedido_io(proc->pcb->PID, t_ms, sock_cpu);
    queue_push(dev->cola_bloqueados, pedido);

    while (!queue_is_empty(dev->cola_bloqueados)) {
        t_instancia_io* inst = buscar_instancia_libre(dev);
        if (!inst) break;
        t_pedido_io* pedido = queue_pop(dev->cola_bloqueados);
        inst->ocupado = true;
        inst->pid_actual = pedido->PID;      
        enviar_pedido_io(pedido, inst->fd);
        destruir_pedido_io(pedido);
    }
    pthread_mutex_unlock(&dev->mutexColaBloqueados);
}

t_instancia_io* buscar_instancia_libre(t_dispositivo_io* dev) {
    if (list_is_empty(dev->instancias)) return NULL; // No hay instancias registradas
    pthread_mutex_lock(&dev->mutexInstancias);
    for (int i = 0; i < list_size(dev->instancias); i++) {
        t_instancia_io* inst = list_get(dev->instancias, i);
        if (!inst->ocupado) {
            pthread_mutex_unlock(&dev->mutexInstancias);
            return inst;
        }
    }
    pthread_mutex_unlock(&dev->mutexInstancias);
    return NULL;
}

void* atenderInstanciaIo(void* arg) {
    t_instancia_io* inst = (t_instancia_io*) arg;
    t_dispositivo_io* dev = inst->dispositivo;
    while (1) {
        int op = recibir_operacion(inst->fd);   // IO_RESPONSE o –1 si se desconecta
        switch (op) {
            case IO_RESPONSE: 
                // 1) recibo el paquete con el PID
                t_list* respuesta = recibir_paquete(inst->fd);
                int pid_hecho = *(int*) list_get(respuesta, 0);
                list_destroy_and_destroy_elements(respuesta, free);

                // 2) libero la instancia
                inst->ocupado = false;

                // 3) desbloqueo el proceso en kernel 
                t_proceso* p = buscarProcesoIO(pid_hecho);
                if (p){
                    log_info(loggerKernel, "## (%d) finalizó I/O y pasa a READY", p->pcb->PID); // TODO: LOG OBLIGATORIO, CORREGIR
                    desbloquearProceso(p);
                } 

                // 4) vuelvo a despachar para ver si hay más pedidos
                pthread_mutex_lock(&dev->mutexColaBloqueados);
                while (!queue_is_empty(dev->cola_bloqueados)) {
                    t_instancia_io* inst = buscar_instancia_libre(dev);
                    if (!inst) break;
                    t_pedido_io* pedido = queue_pop(dev->cola_bloqueados);
                    inst->ocupado    = true;
                    inst->pid_actual = pedido->PID;      
                    enviar_pedido_io(pedido, inst->fd);
                    destruir_pedido_io(pedido);
                    break;
                }
                pthread_mutex_unlock(&dev->mutexColaBloqueados);
                break;
            case -1: 
                // 1) aviso y, si estaba ocupado, finalizo el proceso
                if (inst->ocupado) {
                    t_proceso* p = conseguirProcesoPorPIDEstado(inst->pid_actual, "BLOCKED"); // No quiero eliminar aquellos en SUSP_BLOCKED
                    if (p) finalizarProceso(p);
                }

                // 2) quito esta instancia de la lista
                pthread_mutex_lock(&dev->mutexInstancias);
                for (int i = 0; i < list_size(dev->instancias); i++) {
                    if (list_get(dev->instancias, i) == inst) {
                        list_remove(dev->instancias, i);
                        break;
                    }
                }
                pthread_mutex_unlock(&dev->mutexInstancias);
                free(inst);

                // 3) si ya no quedan instancias
                if (list_is_empty(dev->instancias)) {
                    // a) finalizo todos los pedidos pendientes
                    while (!queue_is_empty(dev->cola_bloqueados)) {
                        t_pedido_io* rem = queue_pop(dev->cola_bloqueados);
                        // 3) desbloqueo el proceso en kernel 
                        t_proceso* p2 =  conseguirProcesoPorPIDEstado(rem->PID, "BLOCKED"); // No quiero eliminar aquellos en SUSP_BLOCKED
                        if (p2) finalizarProceso(p2);
                        destruir_pedido_io(rem);
                    }
                    // b) remuevo el dispositivo completo
                    dictionary_remove_and_destroy(
                        dispositivosIO,
                        dev->id_io,
                        free_dispositivo_io
                    );
                }

                // 4) cierro el hilo
                pthread_exit(NULL);
            default:
                log_error(loggerKernel, "Operación desconocida %d recibida en instancia de I/O '%s'", op, dev->id_io);
            }
        }
}

t_proceso* buscarProcesoIO(int pid) {
    t_proceso* proceso = conseguirProcesoPorPIDEstado(pid, "BLOCKED"); // Puede estar en BLOCKED
    if (!proceso) {
        proceso = conseguirProcesoPorPIDEstado(pid, "SUSPBLOCKED"); // Se pudo haber terminado el Timer y estar en SUSP_BLOCKED
    }
    return proceso;
}