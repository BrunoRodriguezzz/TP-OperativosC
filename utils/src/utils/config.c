#include <commons/config.h>
#include <utils/config.h>
#include <stdio.h>
#include <stdlib.h>

t_config* iniciar_config(void)
{
	t_config* nuevo_config = config_create("kernel.config");

    // if (nuevo_config == NULL) {
    //     printf("No se pudo leer el archivo de configuración\n");
    //     abort();
    // }

    return nuevo_config;
}