# MEMORIA

## Indice

---

- [MEMORIA](#memoria)
  - [Indice](#indice)
  - [Conexiones](#conexiones)
    - [CPU](#cpu)
    - [KERNEL](#kernel)
  - [Proceso](#proceso)
    - [Archivos pseudocódigos](#archivos-pseudocódigos)
    - [Métricas](#métricas)
  - [Esquema de memoria de usuario](#esquema-de-memoria-de-usuario)
    - [Estructuras](#estructuras)
  - [Pedidos](#pedidos)
    - [Inicialización del proceso](#inicialización-del-proceso)
    - [Suspensión de proceso](#suspensión-de-proceso)
    - [Des-suspensión de proceso](#des-suspensión-de-proceso)
    - [Finalización de proceso](#finalización-de-proceso)
    - [Acceso a tabla de páginas](#acceso-a-tabla-de-páginas)
    - [Accesso a espacio de usuario.](#accesso-a-espacio-de-usuario)
      - [Lectura](#lectura)
      - [Escritura](#escritura)
    - [Leer Página completa](#leer-página-completa)
    - [Actualizar página completa](#actualizar-página-completa)
    - [Memory Dump](#memory-dump)
  - [Manejo de SWAP](#manejo-de-swap)


## Conexiones

---

Tenemos multiples conexiones con CPU (porque hay varias CPU).

> DONE

### CPU

No hay que guardar las CPU porque ellas se conectan para hacernos pedidos y nosotros respondemos. 

### KERNEL

Se conecta para pedirme algo y después de que le contesto se desconecta, por lo que no tengo que guardar nada.

## Proceso

---

Por ahora la estructura del proceso en memoria es:

```C
typedef struct {
    int PID;
    t_list* instrucciones;
    int tamanio;
} t_proceso;
```

> DONE

### Archivos pseudocódigos

Por cada PID del sistema se debe leer su archivo pseudocódigo, por lo tanto al recibir un arhivo pseudocódigo va a ocurrir lo siguiente:

1. Recibo la información de kernel (PID, Tamaño, Archivo).
2. Creo un nuevo proceso con esa información
3. Leo el archivo y creo la lista de instrucciones.
4. Agrego esas intrucciones a proceso.
5. Guardo esto en el diccionario global de procesos.

> DONE

### Métricas

Son por proceso y se muestran al finalizar/destruir un proceso:

1. Cantidad de accesos a Tablas de Páginas.
2. Cantidad de Instrucciones solicitadas.
3. Cantidad de bajadas a SWAP.
4. Cantidad de subidas a Memoria Principal o al espacio contiguo de memoria.
5. Cantidad de Lecturas de memoria.
6. Cantidad de Escrituras de memoria.

Se podría hacer de dos formas esto:

1. Agregar las métricas a `t_proceso`.
2. Tener un `struct` que sea métricas que este separado.

> DONE, se eligio la opción 2

## Esquema de memoria de usuario

---

Vamos a usar una paginación jerárquica multinivel:
- La cantidad de entradas es la misma para cada nivel y está definida en el archivo de configuración.
- El nivel está también definido en el archivo de configuración.

> DONE, se implemento con una paginación multinivel por proceso y el uso de un bit map para saber que páginas están ocupadas.

### Estructuras

1. Espacio contiguo de memoria (void*). Representará el espacio de usuario de la misma, donde los procesos podrán leer y/o escribir. ESTO NO LO ENTENDI

> Básicamente en las globales hay un void* espacio que es un `malloc` de la cantidad de memoria que tenemos. 

2. Las tablas de páginas, que representarán el espacio de Kernel.

> DONE, son únicas por proceso.

3. Un archivo de SWAP denominado `swapfile.bin`.
4. Listado de métricas. -> Están separados del proceso.

> DONE, se guardan en un diccionario por el pid del proceso

## Pedidos

---

### Inicialización del proceso

Esto lo dividimos en dos:

#### Solicitud de memoria

Primero el kernel nos pregunta si tenemos espacio. (SOLMEMORIAKERNEL)

> DONE, implementado para preguntar si quedan páginas suficientes para iniciar ese proceso.

#### Crear proceso

1. Ya me pregunto si tengo espacio por lo que tengo que crearlo (igual puedo verificar nuevamente).
2. Creo `t_proceso`.
3. Si las métricas están a parte tengo crear esa estructura.
4. Tengo que guardar ese `t_proceso` en el diccionario global y quizás las métricas también.
5. ACTUALIZAR EL TAMAÑO DISPONIBLE
   1. Consiste en restar el número de páginas que fueron usadas.
6. Creo la tabla de páginas de ese proceso.
7. Envío un 1. (es lo que espera Kernel creo).

En caso de que no haya espacio devuelvo un -1 (cualquier número menos el 1).

> DONE, es la función `iniciar_proceso`.

### Suspensión de proceso

Ocurre cuando un proceso es suspendido. Por lo tanto debemos liberar su espacio en memoria:

1. Escribimos en SWAP solo la información necesaria
   1. Por información necesaria entiendo el `t_proceso` unicamente.
   2. Esto implica borrar el `t_proceso` que tenemos?

> El `t_proceso` nunca se elimina, lo único que se escribe en el archivo es el contenido de las páginas.

¿Cómo sabemos donde queda ese proceso en el `swapfile.bin`? Para después poder recuperarlo.

> Para solucionar esto se implemento un `t_registro_swap` que guarda la información necesaria para volver a leer el contendo.

> DONE, es la petición `SWAP_IN`

### Des-suspensión de proceso

En este caso queremos traer un proceso del archivo:

1. Comprobamos que tenemos el tamaño necesario. (supongo que tengo).
2. Leo el contenido del SWAP correspondiente al proceso que quiero. Se puede hacer de dos formas:
   1. Leer el archivo hasta encontrar el proceso que busco. 
   2. Saber donde buscar. --> Optamos por esta con el `t_registro_swap`
3. Escribirlo en los marcos asignados
   1. Como se los marcos asignados --> Al crear la nueva tabla automáticamente se le asignan los marcos con el bit map.
4. Liberar el espacio de SWAP. --> No hay espacio en el SWAP file, simplemente escribimos ahi, nunca borramos.
5. Actualizar métricas.
6. Enviar un 1.
   1. Revisar implementación en KERNEL.

> DONE, es la función swap_out

### Finalización de proceso

Consiste en:

1. Liberar su espacio de memoria.
2. Marcar como libres sus entradas en SWAP.
3. Loggear todas las métricas.

> DONE, es la función `finalizar_proceso`.

### Acceso a tabla de páginas

Vamos a responder con el número de marco correspondiente, para este paso hay que considerar dos valores de la configuración:

- Niveles de tablas.
- Retardo de acceso.

Va a consistir en:

1. Ir tabla por tabla. Considerando:
   1. El retraso por acceso a cada una. El retraso es en la solicitud a memoria, no en cada acceso a la tabla.
   2. Actualizar el conteo de métricas. El conteno es por acceso a tabla (es decir, cada acceso a un nivel aumenta el contador) o es una acceso general?
2. Encontrar el frame correspondiente.
3. Devolverlo.

### Accesso a espacio de usuario.

Tenemos dos casos posibles:

#### Lectura

1. Vamos a la posición que recibimos.
2. Conseguimos el valor que se encuantra ahí.
3. Devolvemos el valor.

> DONE, es la función `manejar_read_memoria`

#### Escritura

1. Vamos a la posición que recibimos.
2. Escribimos lo que conseguimos en esa posición.
3. En caso de que todo haya salido bien devolvemos OK.

> DONE, es la función `manejar_write_memoria`.

### Leer Página completa

Vamos a devolver el contenido completo de la página.

1. Recibimos la dirección física dentro de la memoria de Usuario.
2. Verificamos que la dirección que recibimos coincide con el byte 0 de la página.
3. Obtenemos el contenido completo.
4. Devolvemos el contenido completo.

### Actualizar página completa

Vamos a realizar una escritura sobre la página. Todo en memoria de Usuario.

1. Recibimos una dirección física.
2. Escribimos a partir del Byte 0.
3. Respondemos con OK.

### Memory Dump

Vamos a realizar un Dump de un proceso:

1. Tenemos que crear un nuevo archivo.
   1. Formato: `"<PID><TIMESTAMP>.dmp"`.
   2. Tiene que estar en la ruta definida por el archivo de configuración.
2. Agregamos al archivo la memoria total reservada por el proceso.
3. Agregamos al archivo todo el contenido en memoria del proceso. Asumo que se refiere a:
   1. Todo el contenido del `t_proceso`.
   2. Todas sus métricas.
   3. El contenido de las páginas que modifico?

## Manejo de SWAP

---

Vamos a tener una especie de submódulo (módulo de SWAP) que se va a encargar de manejar las peticiones de lectura y escritura en SWAP.

- Vamos a contar con archivo `swapfile.bin`.
  - La ubicación del mismo esta en el archivo de configuración.
  - Se utilizará para la suspensión de los procesos.
- Va a contener, el contenido de las páginas del proceso
  - Esto va a implicar que tengamos que una/s estructura/s para saber donde se encuentran las páginas de cada proceso.
- Tenemos que poder volver a cargar estas páginas en la memoria principal.

No es necesario guardar ninguna estructura administrativa.

> Todo esto esta resuelto en el archivo `swap.c` a excepción de los `struct` que estan en `globales_memoria.h`