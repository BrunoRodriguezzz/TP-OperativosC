#include "main.h"

int main(int argc, char* argv[]) {
    inicializarKernel();
    crearProcesoInicial(argv[1], argv[2]); // argv[1] = archivo_pseudocódigo, argv[2] = tamanio Los dos son char*
    terminal();
    while(1){}
    return 0;
}