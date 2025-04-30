#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <threads.h>
#include <utils/pcb.h>
#include "comunicaciones_cpu.h"

void fetch(int conexion_memoria, pcb* pcb);