#ifndef _PLANIFICADORCP_H
#define _PLANIFICADORCP_H

#include <configKernel.h>
#include <semaforos.h>
#include <commons/collections/queue.h>
#include <conexionesKernel.h>
#include <helpersPlanificacion.h>

void planificarSinDesalojo();
void* planificadorCortoPlazo();
void planificarConDesalojo();
void solicitarSWAP(t_proceso* proceso);

#endif /* _PLANIFICADORCP_H */