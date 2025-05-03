#ifndef _CONFIGIO_H_
#define _CONFIGIO_H_

#include <utils/config.h>
#include <commons/string.h>
#include <stdlib.h>
#include <string.h>

#define CONFIG_IO_PATH "io.config"

typedef struct {
    char* ipKernel;
    char* puertoKernel;
    char* logLevel;
} t_config_io;

// Config del Kernel Global
extern t_config_io* configIO;

void iniciar_config_io();
void liberar_config_io();

#endif /* _CONFIGIO_H_ */