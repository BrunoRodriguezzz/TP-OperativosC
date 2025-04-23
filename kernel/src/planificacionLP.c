#include "planificacionLP.h"

t_dictionary* diccionarioColasDeEstados;
//Cambiar el enum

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
    
}
