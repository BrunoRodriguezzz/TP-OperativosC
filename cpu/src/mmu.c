#include "mmu.h"

/* 
que hacemos aca?

1) dividimos la dir logica en
                -->nro de pag
                -->desplazamiento
2) consultar TLB

3) si no esta en la TLB --> pedirle a memoria el marco de pag (frame)

4) armar dir fisica 
        dir fisica = marco * tam pag + desplaz 

*/

//uint32_t traducir_a_fisica(int pid, uint32_t dir_logica){
    
//    uint32_t nro_pagina = 



//}


#include "mmu.h"

int traducir_a_fisica(int pid, int direccion_logica) {

    int nro_pagina = direccion_logica / tamanio_pagina();

    int desplazamiento = direccion_logica % tamanio_pagina();

    int entrada_actual = nro_pagina;
    int tabla_actual = obtener_tabla_nivel_1(pid); // TODO

    int cant_entradas_tabla = obtener_cantidad_entradas_tabla(); // TODO

    for (int nivel = 1; nivel <= cantidad_niveles; nivel++) {
        int entrada_nivel = floor(entrada_actual / pow(cant_entradas_tabla, cantidad_niveles - nivel)) % cant_entradas_tabla;

        tabla_actual = obtener_tabla_siguiente(tabla_actual, entrada_nivel, conexion_memoria);

        if (tabla_actual == -1) {
            log_error(logger, "Error al obtener tabla de nivel %d para PID %d", nivel, pid);
            return -1;
        }
    }

    int dir_fisica = obtener_direccion_fisica(tabla_actual, entrada_actual % cant_entradas_tabla, conexion_memoria);

    if (dir_fisica == -1) {
        log_error(logger, "Error al obtener dirección física para PID %d", pid);
        return -1;
    }

    dir_fisica += desplazamiento;

    return dir_fisica;
}

int tamanio_pagina() {
        // pedir tam pagina a memoria
    return tam_pagina;
}