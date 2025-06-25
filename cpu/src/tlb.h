#ifndef TLB_CPU_H_
#define TLB_CPU_H_

#include <main.h>
#include <sys/time.h>

typedef struct {
    int pid;
    int pagina;
    int marco;
    int timestamp;
    bool valido;
} entrada_tlb;

extern entrada_tlb* tlb;
extern pthread_mutex_t mutex_tlb;

int obtener_timestamp();
int buscar_en_tlb(int pid, int pagina);
void agregar_a_tlb(int pid, int pagina, int marco);
void eliminar_tlb_de_pid(int pid);

#endif