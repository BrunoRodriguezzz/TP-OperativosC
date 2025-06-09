#ifndef UTILSK_H_
#define UTILSK_H_

#include <commons/log.h>
#include <commons/config.h>
#include <configKernel.h>
#include <conexionesKernel.h>
#include <t_proceso.h>
#include <planificacionLP.h>
#include <planificadorCP.h>

// #include <utils/conexiones.h>
// #include <utils/envios.h>
// #include <utils/paquetes.h>
// #include <utils/loggerKernel.h>
// #include <utils/config.h>

// Declaración de la función terminar_programa
void terminar_programa(int conexion, t_log* loggerKernel, t_config* config);

#endif /* UTILS_K_ */