#include "planificacionLP.h"

// Declaro los distintos semáforos que se van a ir usando para coordinar los hilos de los procesos.
// Del otro TP
// sem_t sem_multiprogramacion;
// sem_t habilitar_corto_plazo;
// sem_t hay_en_estado_ready;
// sem_t hay_en_estado_new;
// sem_t desalojo_proceso;
// sem_t hay_proceso_exec;
// sem_t hay_proceso_en_bloq;
// sem_t sem_vrr;
// sem_t sem_proceso_create;  // ← aquí

//Cambiar el enum

void iniciarPlanificacionLargoPlazo() {
    // inicializarTodosLosSemaforos(); //TODO funcion, nose si va aca.
    pthread_t hiloPlanificador;
    pthread_create (&hiloPlanificador, NULL, planificadorLargoPlazo, NULL); 
    pthread_detach(hiloPlanificador);
}

void planificadorLargoPlazo() {
    while(1) {
        sem_wait(&habilitar_largo_plazo); // Es un semaforo que indica 2 cosas: llego un proceso o se libero espacio. Por cualquiera planifico.
        procesarCola(ESTADO_SUSPREADY, &cola_SUSP_READY);
        procesarCola(ESTADO_NEW, &cola_new);
    }
}

void procesarCola(char* estado, pthread_mutex_t* mutex) {
    pthread_mutex_lock(mutex); // Bloqueo el mutex para la cola
    t_list* cola = dictionary_get(diccionarioColasDeEstados, estado);
    pthread_mutex_unlock(mutex); // Desbloqueo el mutex
    t_proceso* proceso;
    while (!list_is_empty(cola)) {
        proceso = list_get(cola, 0); // Obtengo siempre el primero porque se que los agrego en orden.
        if (solicitarEspacioMemoria(proceso->tamanioProceso)) {
            pasarProcesoAReady(proceso);
            pthread_mutex_lock(mutex); // Bloqueo el mutex para la cola
            list_remove(cola, 0);
            pthread_mutex_unlock(mutex); // Desbloqueo el mutex
            // TODO Envio lo que necesite memoria. tamanio, archivo y pid.
        } else {
            break;
        }
    }
}

// void terminal() {
//     char* leido = readline("Para iniciar la planificacion de largo plazo, presione ENTER: ");
//     while(leido != NULL) {
//         free(leido);
//         leido = readline("Para iniciar la planificacion de largo plazo, presione unicamente ENTER: ");
//     }
//     iniciarPlanificacionLargoPlazo();
//     free(leido);
// }

// Cambio la función de terminal porque hasta donde entiendo readline no retorna null sino una cadena vacía al mandarle un enter

void terminal () {
    char* leido;
    do{
        leido = readline("Para iniciar la planificacion de largo plazo, presione ENTER: ");
        if (!leido){
            exit(1); // Si leido == NULL es o un error o un EOF
        }

    } while (strlen(leido) != 0);
    free(leido);

    iniciarPlanificacionLargoPlazo();
}

// Por ahora no se si va a ser necesario hacerlo de esta forma.
// int informar_a_memoria_creacion_proceso(char* archivo_de_proceso, int pidProc){
//     t_paquete* paquete = crear_paquete(INICIAR_PROCESO);

//     agregar_a_paquete(paquete, &pidProc, sizeof(int));
//     agregar_a_paquete_string(paquete, archivo_de_proceso, strlen(archivo_de_proceso) + 1);

//     enviar_paquete(paquete, config_kernel->SOCKET_MEMORIA);
//     eliminar_paquete(paquete);
// }

/*
Pasos planificador LP:
1. Empieza en STOP y se inicia con un ENTER
2. Se empieza a ejecutar.
3. Cuando llega un proceso a la cola NEW, se lo planifica dependendiendo del algoritmo.
    FIFO: First In First Out, sencillo.
    PMCP: Proceso Más Corto Primero. Hay que dejar la cola ordenada. 
3.1: Si memoria tiene espacio el proceso se lo manda a READY, y despues se sigue planificando. 
3.2: Si no hay espacio en memoria, se lo deja en NEW y se espera a que se haya terminado un proceso. 
4. Puede darse que llegue un proceso cuando la memoria no tenia espacio. 
    Si el algoritmo es FIFO, se lo deja en NEW y se espera a que haya espacio.
    Si el algoritmo es PMCP, se tiene que revisar si hay espacio en memoria para ese proceso. 

Cosas por hacer: 
- Hacer varias listas una para cada estado. 
- Inicializar cada una de las listas.
- Revisar semáforos. 
   - Buscar zonas críticas.
   - Buscar casos de constructor y consumidor.
    - El planificador de corto plazo es el consumidor y el largo plazo es el productor. No se si hay más.
   - Probablemente uno por lista (REVISAR).
- Hacer que inicie con un ENTER.
- Que significa que llega un proceso? Que nos dan?
- De donde sale el tamaño del proceso?
- Hacer el algoritmo FIFO y PMCP.
*/

/*
Preguntas planificación
    1. ¿De donde nos llegan los procesos? Qué es lo que nos llega (archivo, ruta)?
    2. ¿Como inicializo el estado de la cola en NEW? Quien se encarga de hacer eso?
    3. Como ves el crear un diccionario que almacene las colas de los estados?

*/