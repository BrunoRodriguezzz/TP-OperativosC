# TP-OperativosC - UTN FRBA

[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/BrunoRodriguezzz/TP-OperativosC)

Este proyecto consiste en el desarrollo de un **Sistema Distribuido** que simula el funcionamiento de un Sistema Operativo real, como parte del Trabajo Práctico de la cátedra de Sistemas Operativos de la UTN FRBA.

## Descripción General

El sistema está compuesto por cuatro módulos independientes que se comunican a través de sockets TCP utilizando un protocolo personalizado. El objetivo principal es simular los componentes fundamentales de un SO: planificación de procesos, gestión de memoria virtual con paginación y ejecución de instrucciones de hardware.

## Arquitectura del Sistema

```mermaid
flowchart TD
    subgraph "Sistema Operativo Simulado"
        K[Kernel] <--> C[CPU]
        K <--> M[Memoria]
        K <--> IO[Módulos I/O]
        C <--> M
    end

    subgraph "Módulos I/O"
        IO1[Teclado]
        IO2[Disco]
        IO3[Genérico]
    end

    IO <--> IO1
    IO <--> IO2
    IO <--> IO3

    style K fill:#f9f,stroke:#333,stroke-width:2px
    style C fill:#bbf,stroke:#333,stroke-width:2px
    style M fill:#dfd,stroke:#333,stroke-width:2px
    style IO fill:#ffd,stroke:#333,stroke-width:2px
```

## Módulos del Proyecto

### 🧠 Kernel (Orquestador)
Es el núcleo del sistema y el encargado de la gestión de recursos.
- **Planificación:** Implementa planificadores de Largo Plazo (admisión) y Corto Plazo (despacho a CPU).
- **Gestión de Estados:** Administra el ciclo de vida de los procesos (NEW, READY, EXEC, BLOCK, EXIT).
- **Sincronización:** Coordina las solicitudes de los dispositivos de Entrada/Salida.

### ⚡ CPU (Unidad de Procesamiento)
Simula el comportamiento del hardware encargado de ejecutar los procesos.
- **Ciclo de Instrucción:** Implementa las etapas de Fetch, Decode y Execute.
- **MMU (Memory Management Unit):** Gestiona la traducción de direcciones lógicas a físicas.
- **TLB (Translation Lookaside Buffer):** Optimiza la traducción de direcciones mediante una caché de páginas.

### 💾 Memoria (Almacenamiento)
Actúa como la memoria física principal del sistema.
- **Paginación:** Administra tablas de páginas y la asignación de marcos (*frames*).
- **Swap:** Gestiona la persistencia de procesos que no caben en la memoria física mediante un esquema de intercambio.
- **Acceso a Datos:** Provee los datos e instrucciones necesarios a la CPU y recibe actualizaciones.

### 🔌 I/O (Entradas/Salidas)
Representa los dispositivos externos del sistema.
- **Simulación:** Emula retardos de tiempo (*timed delays*) para tareas de entrada/salida.
- **Interfaces:** Soporta diferentes tipos de dispositivos como teclados, discos o interfaces genéricas.
- **Comunicación:** Se conecta al Kernel para recibir y notificar la finalización de peticiones.

## Dependencias

Para poder compilar y ejecutar el proyecto, es necesario tener instalada la biblioteca [so-commons-library] de la cátedra:

```bash
git clone https://github.com/sisoputnfrba/so-commons-library
cd so-commons-library
make debug
make install
```

## Compilación y Ejecución

Cada módulo se compila de forma independiente. El ejecutable resultante se guarda en la carpeta `bin` de cada módulo.

Ejemplo para el Kernel:
```sh
cd kernel
make
./bin/kernel
```

## Guías Útiles

- [Cómo utilizar el debugger](https://docs.utnso.com.ar/guias/herramientas/debugger)
- [Gestión de Memoria y Paginación](https://docs.utnso.com.ar/guias/programacion/punteros)
- [Guía de Sockets en C](https://docs.utnso.com.ar/guias/programacion/sockets)

[so-commons-library]: https://github.com/sisoputnfrba/so-commons-library
