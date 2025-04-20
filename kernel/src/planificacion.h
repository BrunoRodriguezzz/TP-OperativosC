#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/string.h>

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