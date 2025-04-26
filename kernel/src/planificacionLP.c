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
    for (int i = 0; i < CANTESTADOS; i++)
    {
        t_list* cola = list_create();
        dictionary_put(diccionarioColasDeEstados, keys[i], cola);
    }
}

void iniciarPlanificacionLargoPlazo() {
    // Lo primero que tenemos que hacer, es arrancar un hilo que reciba Enter y ahi revise la cola para pasar procesos al estado READY
    pthread_t hiloPlanificador;
    pthread_create (&hiloPlanificador, NULL, planificadorLargoPLazo, NULL); // TODO función planificadorLargoPLazo
    pthread_detach(hiloPlanificador);
}


void crearProceso(char *archivo_de_proceso) { // Recibe un string de pseudocodigo con el nombre o ruta del archivo que define las instrucciones del proceso
    sem_wait(&sem_proceso_create);       

    pcb* nuevo = crearPCB();            
    if (nuevo == NULL) {
        log_error(logger, "Error al crear PCB");
        sem_post(&sem_proceso_create);
        return NULL;
    }

    // Después habría que setear el tamaño del proceso y loggearlo 
    // TODO Buscar como se hace para obtener el tamaño del proceso
    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", /*tamaño proceso*/);

    // 4. Aviso a Memoria para inicializarlo
    int tamanio_proceso = 0; // TODO Cambiar por el tamaño del proceso
    solicitarEspacioMemoria(tamanio_proceso); // Hay q mandar el archivo??
    // informar_a_memoria_creacion_proceso(archivo_de_proceso, nuevo->PID); 
    
    int ok;
    recv(config_kernel->SOCKET_MEMORIA, &ok, sizeof(int), MSG_WAITALL);

    if (ok == 1) {
        // 5.a. Memoria ok → encolo en NEW y señalizo al PLP
        pthread_mutex_lock(&mutex_estado_new);
        list_add(cola_new, nuevo); 
        pthread_mutex_unlock(&mutex_estado_new);
        sem_post(&hay_en_estado_new);
    } else {
        // 5.b. Error Memoria → destruyo el PCB para no filtrar recursos
        log_error(logger, "No hay espacio para el proceso %d", nuevo->PID);
        destruirPCB(nuevo);
    }

    sem_post(&sem_proceso_create);       // 6. Liberar permiso para crear otro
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