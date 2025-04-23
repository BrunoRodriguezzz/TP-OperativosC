#ifndef PLANIFICACIONLP_H_
#define PLANIFICACIONLP_H_
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/string.h>
#include <configKernel.h>
#include <utils/pcb.h>

//Declaración de cada una de las colas de procesos como un diccionario.
extern t_dictionary diccionarioColasDeEstados;

enum estados {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSPBLOCKED,
    SUSPREADY,
    EXIT,
    CANTESTADOS
};

#define ESTADO_NEW         "NEW"
#define ESTADO_READY       "READY"
#define ESTADO_EXEC        "EXEC"
#define ESTADO_BLOCKED     "BLOCKED"
#define ESTADO_SUSPBLOCKED "SUSPBLOCKED"
#define ESTADO_SUSPREADY   "SUSPREADY"
#define ESTADO_EXIT        "EXIT"

#endif /* UTILS_H_ */

int informar_a_memoria_creacion_proceso(char* archivo_de_proceso, int pidProc);
void crearProceso(char *archivo_de_proceso);