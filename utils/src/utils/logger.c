#include <utils/logger.h>

t_log* iniciar_logger(void)
{
	t_log* nuevo_logger = log_create("kernel_log.log", "CLIENTE_KERNEL", true, LOG_LEVEL_INFO);

    // if (nuevo_logger == NULL) {
    //     printf("No se pudo crear el logger\n");
    //     abort();
    // }

    return nuevo_logger;
}
