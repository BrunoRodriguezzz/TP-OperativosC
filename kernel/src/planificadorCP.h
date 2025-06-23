#ifndef _PLANIFICADORCP_H
#define _PLANIFICADORCP_H

#include <utilsKernel/semaforos.h>
#include <utilsKernel/configKernel.h>
#include <utilsKernel/conexionesKernel.h>
#include <utilsKernel/t_proceso.h>
#include <commons/collections/queue.h>
#include <helpersPlanificacion.h>

void planificarSinDesalojo();
void* planificadorCortoPlazo();
void planificarConDesalojo();
void* atenderCPU(void* arg);

#endif /* _PLANIFICADORCP_H */