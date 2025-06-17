#include "manejoIO.h"

extern t_dictionary* dispositivosIO;  // declarado en manejoIo.h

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

    // lanzamos hilo para atender esta instancia de I/O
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
    // si no queda libre, proceso queda en cola_bloqueados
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