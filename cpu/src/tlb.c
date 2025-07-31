#include "tlb.h"

entrada_tlb* tlb;

int obtener_timestamp() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int)(tv.tv_sec) * 1000 + (tv.tv_usec / 1000);
}

int buscar_en_tlb(int pid, int pagina) {
    pthread_mutex_lock(&mutex_tlb);
    if (entradas_tlb == 0 || tlb == NULL) { // si la cantidad de entradas de la TLB es cero, entonces quedará deshabilitada
        pthread_mutex_unlock(&mutex_tlb);
        return -1; // TLB deshabilitada
    }

    for (int i = 0; i < entradas_tlb; i++) {
        if (tlb[i].valido && tlb[i].pid == pid && tlb[i].pagina == pagina) {
            if (strcmp(algoritmo_tlb, "LRU") == 0) {
                tlb[i].timestamp = obtener_timestamp(); // Solo actualiza timestamp en LRU
            }
            pthread_mutex_unlock(&mutex_tlb);
            return tlb[i].marco;
        }
    }
    pthread_mutex_unlock(&mutex_tlb);
    return -1; // sucede un TLB MISS, por lo tanto, hay que pedirle a Memoria el marco de página
}

void agregar_a_tlb(int pid, int pagina, int marco) {
    pthread_mutex_lock(&mutex_tlb);
    if (entradas_tlb == 0 || tlb == NULL) {
        pthread_mutex_unlock(&mutex_tlb);
        return; // TLB deshabilitada
    }

    int tiempo = obtener_timestamp();

    // Se busca un slot vacío
    for (int i = 0; i < entradas_tlb; i++) {
        if (!tlb[i].valido) {
            log_debug(logger, "TLB Add: PID %d, Página %d, Marco %d", pid, pagina, marco);
            tlb[i] = (entrada_tlb){pid, pagina, marco, tiempo, true}; // esto es un equivalente a asignar cada atributo de tlb[i]
            pthread_mutex_unlock(&mutex_tlb);
            return;
        }
    }

    // si la TLB está llena, entonces hay que buscar una víctima según el algoritmo
    int victima = 0;
    for (int i = 1; i < entradas_tlb; i++) {
        if ((strcmp(algoritmo_tlb, "LRU") == 0 && tlb[i].timestamp < tlb[victima].timestamp) ||
            (strcmp(algoritmo_tlb, "FIFO") == 0 && tlb[i].timestamp < tlb[victima].timestamp)) {
            victima = i;
        }
    }

    // Se reemplaza la entrada de la víctima
    log_debug(logger, "Reemplazando entrada TLB: PID %d, Página %d, Marco %d", tlb[victima].pid, tlb[victima].pagina, tlb[victima].marco);
    tlb[victima] = (entrada_tlb){pid, pagina, marco, tiempo, true};
    pthread_mutex_unlock(&mutex_tlb);
}

void eliminar_tlb_de_pid(int pid) {
    pthread_mutex_lock(&mutex_tlb);
    for (int i = 0; i < entradas_tlb; i++) {
        if (tlb[i].valido && tlb[i].pid == pid) {
            tlb[i].valido = false;
        }
    }
    pthread_mutex_unlock(&mutex_tlb);
}