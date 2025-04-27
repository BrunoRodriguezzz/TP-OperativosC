#include "planificacionLP.h"

// Declaro los distintos semáforos que se van a ir usando para coordinar los hilos de los procesos.
sem_t sem_multiprogramacion;
sem_t habilitar_corto_plazo;
sem_t hay_en_estado_ready;
sem_t hay_en_estado_new;
sem_t desalojo_proceso;
sem_t hay_proceso_exec;
sem_t hay_proceso_en_bloq;
sem_t sem_vrr;
sem_t sem_proceso_create;  // ← aquí

t_dictionary* diccionarioColasDeEstados;
//Cambiar el enum

// TODO: Quizas cambiar el diccionario por listas independientes.
void inicializarDiccionarioEstados() {
    diccionarioColasDeEstados = dictionary_create();
    char* keys[CANTESTADOS] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSPBLOCKED", "SUSPREADY", "EXIT"};
    for (int i = 0; i < CANTESTADOS; i++) {
        t_list* cola = list_create();
        dictionary_put(diccionarioColasDeEstados, keys[i], cola);
    }
}

void iniciarPlanificacionLargoPlazo() {
    // Lo primero que tenemos que hacer, es arrancar un hilo que reciba Enter y ahi revise la cola para pasar procesos al estado READY
    pthread_t hiloPlanificador;
    pthread_create (&hiloPlanificador, NULL, planificadorLargoPlazo, NULL); // TODO función planificadorLargoPLazo
    pthread_detach(hiloPlanificador);
}

void* planificadorLargoPlazo() {
    while(1) {
        // TODO Tiene que haber un semaforo que me indique 2 cosas: llego un proceso, se libero espacio. Por cualquiera planifico.
        t_list* colaNew = dictionary_get(diccionarioColasDeEstados, ESTADO_NEW); // TODO Poner semaforos :D
        t_proceso* proceso;
        while (!list_is_empty(colaNew)) { // Podrían liberarse espacio pero no haber procesos en NEW.
            proceso = list_get(colaNew, 0); // Obtengo siempre el primero porque se que los agrego en orden.
            if (solicitarEspacioMemoria(proceso->tamanioProceso)) {
                pasarProcesoAReady(proceso); // TODO Pasar el proceso a READY.
                list_remove(colaNew, 0); // TODO Lo saco de la cola NEW usando semaforos.
                // TODO Envio lo que necesite memoria.
            } else {
                break;
            }
        }
    }
}


void crearProceso(char *archivo_de_proceso, int tamanio) { // Recibe ruta del archivo pseudocodigo y el tamaño.
    sem_wait(&sem_proceso_create); // TODO Esta bien el semáforo, despues ver como lo llamamos.

    // 1° Creo el pcb
    pcb* nuevo = crearPCB();            
    if (nuevo == NULL) {
        log_error(logger, "Error al crear PCB");
        sem_post(&sem_proceso_create);
        return NULL;
    }
    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo->PID);
    agregarProcesoANew(nuevo); // TODO Agrego el pcb a la cola NEW

    // // 2° Consulto a memoria si hay espacio para el proceso
    // if(solicitarEspacioMemoria(tamanio)) { // 2.a. Memoria ok → encolo en NEW y señalizo al PLP
    //     // TODO: Envio el archivo a memoria
    //     pthread_mutex_lock(&mutex_estado_new);
    //     pasarProcesoAReady(nuevo); // TODO Pasar el proceso a READY
    //     pthread_mutex_unlock(&mutex_estado_new);
    //     sem_post(&hay_en_estado_new); // De esta forma el PLP sabe que tiene que planificar un proceso.
    // }
    // else { // 2.b. Memoria no ok → lo mantengo en NEW
    //     log_error(logger, "No hay espacio para el proceso %d", nuevo->PID);
    // }
    // sem_post(&sem_proceso_create);
}

void agregarProcesoALista(pcb* pcb) {
    if(strcmp(configKernel->algoritmo_ingreso_a_ready, "FIFO") == 0) {
        agregarFIFO(pcb);
    }
    else if(strcmp(configKernel->algoritmo_ingreso_a_ready, "PMCP")) {
        agregarPMCP(pcb);
    }
    else {
        log_error(logger, "Algoritmo inválido en la configuracion: %d", configKernel->algoritmo_ingreso_a_ready);
    }
}

void agregarFIFO(pcb* pcb) {
    // TODO Definir como es la lista
    // Suponemos un diccionario por ahora
    t_list* listaNew = dictionary_get(diccionarioColasDeEstados, ESTADO_NEW);
    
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