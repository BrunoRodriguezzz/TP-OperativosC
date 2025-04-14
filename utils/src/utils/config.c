#include <commons/config.h>
#include <utils/config.h>
#include <stdio.h>
#include <stdlib.h>

t_config* iniciar_config(char* archivo)
{
	t_config* nuevo_config = config_create(archivo);

    // if (nuevo_config == NULL) {
    //     printf("No se pudo leer el archivo de configuración\n");
    //     abort();
    // }

    return nuevo_config;
}