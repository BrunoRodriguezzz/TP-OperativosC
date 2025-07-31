#ifndef PLANIFICACIONLP_H_
#define PLANIFICACIONLP_H_

#include <utilsKernel/t_proceso.h>
#include <utilsKernel/configKernel.h>
#include <utilsKernel/conexionesKernel.h>
#include <utilsKernel/semaforos.h>
#include <utils/pcb.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/string.h>
#include <readline/readline.h>
#include <planificadorCP.h> // PUEDE TRAER PROBLEMAS EN EL FUTURO SI NECESITAMOS ALGO EN EL PLANIFICADOR CP DE ESTE HEADER --> LO USAMOS INICIAR EL PLANIFICADOR CP

// int informar_a_memoria_creacion_proceso(char* archivo_de_proceso, int pidProc); 
void iniciarPlanificacionLargoPlazo();
void* planificadorLargoPlazo();
void terminal();
void procesarCola(char* estado, pthread_mutex_t* mutex, bool (*accion)(t_proceso*), estado_proceso enumEstado);
bool enviarInformacionMemoria(t_proceso* proceso);
void crearProcesoInicial(char* archivo_pseudocodigo, char* tamanio);
bool procesarSuspReady(t_proceso* proceso);
void mostrarCola(t_list* cola, char* estado);

#endif /* PLANIFICACIONLP_H_ */