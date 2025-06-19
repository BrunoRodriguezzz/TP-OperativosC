#ifndef _PLANIFICADORCP_H
#define _PLANIFICADORCP_H

#include <configKernel.h>
#include <semaforos.h>
#include <t_proceso.h>
#include <commons/collections/queue.h>
#include <conexionesKernel.h>
#include <helpersPlanificacion.h>

void planificarSinDesalojo();
void* planificadorCortoPlazo();
void planificarConDesalojo();

#endif /* _PLANIFICADORCP_H */