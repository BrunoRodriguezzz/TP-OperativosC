#include "tlb.h"

entrada_tlb* tlb;

int obtener_timestamp() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int)(tv.tv_sec) * 1000 + (tv.tv_usec / 1000);
}

int buscar_en_tlb(int pid, int pagina) {
    for (int i = 0; i < entradas_tlb; i++) {
        if (tlb[i].valido && tlb[i].pid == pid && tlb[i].pagina == pagina) {
            tlb[i].timestamp = obtener_timestamp();
            return tlb[i].marco;
        }
    }
    return -1;
}

void agregar_a_tlb(int pid, int pagina, int marco) {
    int tiempo = obtener_timestamp();

    for (int i = 0; i < entradas_tlb; i++) {
        if (!tlb[i].valido) {
            tlb[i] = (entrada_tlb){pid, pagina, marco, tiempo, true}; // esto es un equivalente a asignar cada atributo de tlb[i]
            return;
        }
    }

    int victima = 0;
    for (int i = 1; i < entradas_tlb; i++) {
        if ((strcmp(algoritmo_tlb, "LRU") == 0 && tlb[i].timestamp < tlb[victima].timestamp) ||
            (strcmp(algoritmo_tlb, "FIFO") == 0 && tlb[i].timestamp < tlb[victima].timestamp)) {
            victima = i;
        }
    }

    tlb[victima] = (entrada_tlb){pid, pagina, marco, tiempo, true};
}

void eliminar_tlb_de_pid(int pid) {  // TODO: Esto se utiliza cuando un proceso finaliza, para limpiar su TLB (EXIT)
    for (int i = 0; i < entradas_tlb; i++) {
        if (tlb[i].valido && tlb[i].pid == pid) {
            tlb[i].valido = false;
        }
    }
}