#ifndef _PLANIFICADORCP_H
#define _PLANIFICADORCP_H

#include <configKernel.h>
#include <semaforos.h>
#include <t_proceso.h>
#include <conexionesKernel.h>

void enviarProcesoACPU(t_proceso* proceso);
void planificarSinDesalojo();
void planificadorCortoPlazo();
void planificarConDesalojo();

#endif /* _PLANIFICADORCP_H */