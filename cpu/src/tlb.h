#ifndef TLB_CPU_H_
#define TLB_CPU_H_

#include <main.h>

typedef struct {
    int pid;
    int pagina;
    int marco;
    int timestamp;
    bool valido;
} entrada_tlb;

extern entrada_tlb* tlb;

#endif