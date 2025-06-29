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

    // Creamos la instancia y le asignamos el dispositivo
    t_instancia_io* inst = malloc(sizeof(*inst));
    inst->fd          = fd_io;
    inst->ocupado     = false;
    inst->dispositivo = dev;          // ← Aquí la asignación clave

    // La agregamos a la lista de instancias de este dispositivo
    list_add(dev->instancias, inst);

    // Creamos un hilo para atender la instancia de I/O
    pthread_t tid;
    pthread_create(&tid, NULL, atenderInstanciaIo, inst);
    pthread_detach(tid);
}

void manejarSyscallIo(t_proceso* proceso, const char* id_io, int tiempo_ms, int socket_cpu) {
    t_dispositivo_io* dev = dictionary_get(dispositivosIO, (char*)id_io);
    if (!dev) {
        log_error(loggerKernel, "I/O \"%s\" no existe → finalizo PID %d",
                  id_io, proceso->pcb->PID);
        finalizarProceso(proceso);
        return;
    }

    // bloqueo y encolo
    t_conexionCPU* cpu = encontrarCpuPorPid(proceso->pcb->PID);
    if (cpu == NULL) {
        log_error(loggerKernel, "No se encontró CPU para PID %d", proceso->pcb->PID);
        finalizarProceso(proceso);
        return;
    }
    bloquearProceso(proceso, cpu);
    queue_push(dev->cola_bloqueados, proceso);

    // intento despachar a instancia libre
    for (int i = 0; i < list_size(dev->instancias); i++) {
        t_instancia_io* inst = list_get(dev->instancias, i);
        if (!inst->ocupado) {
            inst->ocupado = true;
            t_pedido_io* pedido = crear_pedido_io(proceso->pcb->PID, tiempo_ms, socket_cpu);
            enviar_pedido_io(pedido, inst->fd);
            destruir_pedido_io(pedido);
            return;
        }
    }
    // sino queda libre, proceso queda en cola_bloqueados
}

void* atenderInstanciaIo(void* arg) {
    t_instancia_io* inst = (t_instancia_io*) arg;

    while (1) {
        // 1) Recibo la “respuesta” como t_pedido_io
        t_pedido_io* done = recibir_pedido_io(inst->fd);
        int pid_terminado  = done->PID;         
        int sock_cpu       = done->socket_cpu;  
        destruir_pedido_io(done);

        // 2) Marco la instancia como libre
        inst->ocupado = false;

        // 3a) Envío el opcode IO_RESPONSE
        int32_t op_net = htonl(IO_RESPONSE);
        if (send(sock_cpu, &op_net, sizeof(op_net), 0) != sizeof(op_net)) {
            log_error(loggerKernel,
              "Error enviando IO_RESPONSE a PID %d",
              pid_terminado);
        }

        // 3b) Armo el paquete con el PID y lo envío
        t_paquete* paquete = crear_paquete();
        char* pid_str = string_itoa(pid_terminado);
        agregar_a_paquete_string(paquete, pid_str, strlen(pid_str) + 1);
        free(pid_str);
        enviar_paquete(paquete, sock_cpu);
        eliminar_paquete(paquete);

        log_debug(loggerKernel,
                  "Kernel → CPU: IO_RESPONSE para PID %d", pid_terminado);

        // 4) Despacho el siguiente pedido de esta instancia
        t_pedido_io* next = queue_pop(inst->dispositivo->cola_bloqueados);
        if (next) {
            inst->ocupado = true;
            enviar_pedido_io(next, inst->fd);
            destruir_pedido_io(next);
        }
    }

    return NULL;
}