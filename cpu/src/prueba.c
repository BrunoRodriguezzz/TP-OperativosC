#include <utils/main.h>
#include <utils/logger.h>
#include "cpu_config.h"
#include "conexiones_cpu.h"


int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Debe ingresar el identificador de la CPU.\n");
        return EXIT_FAILURE;
    }

    char* id_cpu = argv[1];

    logger = log_create("CPU.log", "CPU", true, LOG_LEVEL_INFO);
    log_info(logger, "Arrancó la CPU %s", id_cpu);

    levantar_configuracion("cpu.config");

    // Conexiones
    conectar_con_kernel_dispatch(id_cpu);
    conectar_con_kernel_interrupt(id_cpu);
    conexion_memoria = conectar_con_memoria();  // GUARDO el socket de Memoria

    // Arrancamos el ciclo de instrucción
    iniciar_ciclo_de_instruccion();  // Esto lo armamos después :)

    terminar_programa(conexion_memoria, logger, config_cpu);

    return 0;
}
