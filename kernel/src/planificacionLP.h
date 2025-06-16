#ifndef PLANIFICACIONLP_H_
#define PLANIFICACIONLP_H_
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/string.h>
#include <configKernel.h>
#include <utils/pcb.h>
#include <conexionesKernel.h>
#include <semaphore.h>
#include <t_proceso.h>
#include <semaforos.h>
#include <readline/readline.h>
#include <planificadorCP.h> // PUEDE TRAER PROBLEMAS EN EL FUTURO SI NECESITAMOS ALGO EN EL PLANIFICADOR CP DE ESTE HEADER --> LO USAMOS INICIAR EL PLANIFICADOR CP

// int informar_a_memoria_creacion_proceso(char* archivo_de_proceso, int pidProc); 
void iniciarPlanificacionLargoPlazo();
void* planificadorLargoPlazo();
void terminal();
void procesarCola(char* estado, pthread_mutex_t* mutex, void (*accion)(t_proceso*));
void enviarInformacionMemoria(t_proceso* proceso);
void crearProcesoInicial(char* archivo_pseudocodigo, char* tamanio);
void solicitarSwapOut(t_proceso* proceso);

#endif /* UTILS_H_ */