#ifndef MAIN_H
#define MAIN_H

#include <utilsKernel/configKernel.h>
#include <commons/log.h>
#include <commons/config.h>
#include <manejoConexiones.h>
#include <planificacionLP.h>
#include <planificadorCP.h>

// Declaración de la función terminar_programa
void terminar_programa(int conexion, t_log* loggerKernel, t_config* config);

#endif /* MAIN_H */