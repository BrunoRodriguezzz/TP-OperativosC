#include <utils/conexiones.h>
#include <utils/envios.h>
#include <utils/paquetes.h>
#include <utils/logger.h>
#include <utils/config.h>
#include <utils/paquetes.h>


extern t_dictionary *diccionario_tabla_de_paginas_porPID;
extern t_dictionary *diccionario_de_instrucciones_porPID;

t_dictionary * diccionario_tabla_de_paginas_porPID;
t_dictionary* diccionario_de_instrucciones_porPID;


void leer_archivo(int socket_kernel);
void crear_proceso(int pid);
void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones);
char* crear_path_instrucciones(char* archivo_path);
void crear_diccionario_tabla_de_paginas_porPID();
void enviar_lista_instrucciones_a_cpu(int socket_cpu, int pid);
void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones);
t_list* obtener_lista_instrucciones(int pid);