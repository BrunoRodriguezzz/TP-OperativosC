#ifndef MEMINST_H_
#define MEMINST_H_

#include "main.h"

extern t_dictionary *diccionario_tabla_de_paginas_porPID;
extern t_dictionary *diccionario_de_instrucciones_porPID;

void leer_archivo(int socket_kernel);
void crear_proceso(int pid);
void agregar_a_diccionario_instrucciones(int pid, t_list *lista_de_instrucciones);
char* crear_path_instrucciones(char* archivo_path);
void crear_diccionario_tabla_de_paginas_porPID();
t_list* obtener_lista_instrucciones(int pid);
void enviar_instruccion_a_cpu(int socket_cpu, int pid);

typedef struct 
{
    int puerto_escucha;
    int tam_memoria;
    int tam_pagina;
    char* path_instrucciones;
    int retardo_respuesta;

} t_config_memoria; //ESTO NO TENEMOS NI PUTISIMA IDEA

extern t_config_memoria* config_memoria;

#endif