#include <utils/main.h>

int main(char* args) {

    int conexionMemoria;
    int conexionKernelDispatch;
    int conexionKernelInterrupt;
	char* ipMemoria;
	char* puertoMemoria;
    char* ipKernel;
    char* puertoDispatch;
    char* puertoInterrupt;

    logger = log_create("CPU.log", "CPU", true, LOG_LEVEL_INFO);
    log_info(logger, "Llego la cabrita!! :3 >:(");
    
    t_config* config = iniciar_config("cpu.config");
    ipMemoria = config_get_string_value(config, "IP_MEMORIA");
    puertoMemoria = config_get_string_value(config, "PUERTO_MEMORIA");
    ipKernel = config_get_string_value(config, "IP_KERNEL");
    puertoDispatch = config_get_string_value(config, "PUERTO_KERNEL_DISPATCH");
    puertoInterrupt = config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT");

    conexionMemoria = crearConexionCliente(ipMemoria, puertoMemoria);
    //conexionKernelDispatch = crearConexionCliente(ipKernel, puertoDispatch);
    conectar_con_kernel(char* id_cpu); //aca hacemos la conexion del interrupt y dispatch y enviamos el id del cpu a kernel
    //conexionKernelInterrupt = crearConexionCliente(ipKernel, puertoInterrupt);

    enviar_mensaje("¡Hola desde CPU!", conexionMemoria);
    enviar_mensaje("¡Hola desde CPU! >:(", conexionKernelDispatch);
    enviar_mensaje("¡Hola desde CPU! :v", conexionKernelInterrupt);
    liberar_conexion(conexionKernelDispatch);
    liberar_conexion(conexionKernelInterrupt);
    terminar_programa(conexionMemoria, logger, config);
    
    return 0;
}
