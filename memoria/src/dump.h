#ifndef _DUMP_H
#define _DUMP_H

#include "globales_memoria.h"
#include <commons/temporal.h>
#include "tabla_paginas.h"
#include <time.h>

int dump(t_proceso* proceso);
char* generarRutaArchivoDump(int pid);
int guardarDumpEnArchivo(char* rutaArchivo, t_list* contenidoDump);
char* generar_timestamp_manual();

#endif /* _DUMP_H */