# Tarea 3 - Sistemas Operativos

Universidad Diego Portales

## Integrantes

- Camila Celis
- Gonzalo Letelier

## Descripción de la tarea

En esta tarea realizamos un simulador de asignación de archivos en C++, utilizando los tres mecanismos que vimos en clases: contigua, enlazada e indexada.

Lo que buscamos con este programa es entender cómo se comporta cada mecanismo al momento de almacenar, eliminar y acceder a los archivos de un disco, además de ver las diferencias que tienen respecto a la fragmentación y el uso del espacio.

## Compilación y ejecución

El programa fue desarrollado y probado en Ubuntu utilizando C++17.

Para compilarlo utilizamos el siguiente comando:

`make`

También se puede compilar de forma directa con:

`g++ -Wall -Wextra -std=c++17 main.cpp -o simulador -lpthread`

Una vez compilado, se ejecuta con:

`./simulador`

Además, decidimos agregar una opción rápida para facilitar las pruebas y no tener que esperar los tiempos reales de la simulación.

`./simulador --rapido`

Esta opción mantiene el funcionamiento del programa y los tiempos simulados, pero sin realizar las esperas reales.

## Datos de entrada

Al iniciar el programa se deben ingresar los siguientes datos:

- Tamaño del disco en MB.
- Tamaño de los bloques en KB.
- Tamaño mínimo de los archivos.
- Tamaño máximo de los archivos.
- Mecanismo de asignación que se quiere utilizar.

Antes de comenzar la simulación, el programa revisa que los valores ingresados sean válidos para evitar problemas durante su ejecución.

## Mecanismos de asignación

### 1. Asignación contigua

Para este mecanismo utilizamos First-fit, debido a que nos permite buscar el primer espacio libre que tenga la cantidad de bloques consecutivos necesarios para almacenar un archivo.

Una ventaja de este mecanismo es que podemos acceder directamente al bloque solicitado. El problema aparece cuando se empiezan a eliminar archivos, ya que se generan espacios libres separados que no siempre pueden ser aprovechados.

### 2. Asignación enlazada

En este mecanismo no es necesario que los bloques estén juntos, ya que cada bloque contiene un puntero que indica la ubicación del siguiente.

Decidimos utilizar punteros de 4 bytes, considerando que estos también ocupan espacio dentro de cada bloque.

A diferencia de la contigua, podemos utilizar los espacios libres que se encuentran separados. Sin embargo, para acceder a un bloque específico tenemos que recorrer los bloques anteriores.

### 3. Asignación indexada

Para este mecanismo utilizamos un bloque adicional por cada archivo, llamado bloque índice, donde se guardan las referencias a sus bloques de datos.

Al igual que en la enlazada, los bloques pueden estar ubicados en distintas partes del disco.

Para acceder a los datos necesitamos dos accesos: uno para consultar el índice y otro para llegar al bloque solicitado.

La desventaja es que necesitamos ocupar espacio adicional para guardar este índice.

## Funcionamiento del programa

Para representar el disco utilizamos un vector, con el cual podemos identificar los bloques que están libres y los que están ocupados por algún archivo.

Durante la simulación se realizan las siguientes operaciones:

- Cada 2 segundos se crea un archivo de tamaño aleatorio.
- Desde el segundo 30, cada 5 segundos se elimina un archivo aleatorio.
- Desde el segundo 30, cada 5 segundos se realiza un acceso a una posición lógica de un archivo existente.

Cuando coinciden estas operaciones, primero eliminamos el archivo, después realizamos el acceso y finalmente creamos el nuevo archivo.

La simulación termina cuando ya no es posible almacenar un nuevo archivo, ya sea por falta de espacio o por fragmentación externa, dependiendo del mecanismo utilizado.

## Funciones principales

| Función | Descripción |
|---|---|
| configure | Solicita y valida los datos ingresados. |
| allocateContiguous | Busca y asigna bloques consecutivos. |
| allocateLinked | Asigna bloques utilizando punteros. |
| allocateIndexed | Asigna bloques mediante un índice. |
| createFile | Crea un archivo dentro del disco. |
| createRandomFile | Genera un archivo de tamaño aleatorio. |
| deleteFile | Elimina un archivo y libera sus bloques. |
| deleteRandomFile | Selecciona un archivo aleatorio para eliminarlo. |
| accessRandomFile | Realiza un acceso y obtiene la ubicación física de los datos. |
| getSpaceInfo | Obtiene información del espacio libre y la fragmentación. |
| displayStatistics | Muestra las estadísticas finales. |
| runSimulation | Controla la ejecución y los tiempos de la simulación. |

## Fragmentación externa

Para calcular la fragmentación externa tomamos en cuenta la cantidad de bloques libres y el tamaño del mayor segmento libre consecutivo.

La fórmula que utilizamos fue:

F = (1 - mayor segmento libre / total de bloques libres) × 100

En caso de que no existan bloques libres, el programa muestra una fragmentación externa del 0 %.

Este cálculo nos permite observar qué tan separados se encuentran los espacios libres del disco y cómo esto afecta principalmente a la asignación contigua.

## Decisiones durante el desarrollo

Al momento de desarrollar el programa decidimos:

- Trabajar con 1024 KB por MB y 1024 bytes por KB.
- Utilizar punteros y referencias de 4 bytes.
- Utilizar First-fit para la asignación contigua.
- Limitar la cantidad de bloques a un millón para evitar un uso excesivo de memoria.
- Limitar el tamaño del disco a 1.048.576 MB.
- Utilizar un bloque índice por archivo en la asignación indexada.
- Comprobar que el tamaño del disco sea divisible por el tamaño de los bloques.
- Utilizar chrono para manejar los tiempos.
- Agregar el modo rápido para facilitar las pruebas del programa.

## Pruebas realizadas

Durante el desarrollo realizamos distintas pruebas para comprobar que los tres mecanismos funcionaran correctamente.

Una de las pruebas fue realizada utilizando un disco de 1 MB, bloques de 4 KB y archivos de 48 KB.

Los resultados fueron los siguientes:

| Resultado | Contigua | Enlazada | Indexada |
|---|---:|---:|---:|
| Archivos creados | 26 | 23 | 23 |
| Archivos eliminados | 5 | 4 | 4 |
| Bloques ocupados | 252 | 247 | 247 |
| Utilización del disco | 98,44 % | 96,48 % | 96,48 % |
| Promedio de accesos | 1 | 7,75 | 2 |

También probamos el ingreso de valores incorrectos, distintos tamaños de archivos, la asignación de bloques no consecutivos y la fragmentación externa.

Para comprobar que los tiempos funcionaran correctamente utilizamos el comando time. Obtuvimos un tiempo real de 54,006 segundos para una simulación de 54 segundos.

Algunos de los resultados de nuestras pruebas se encuentran en los siguientes archivos:

- prueba_enlazada.txt
- prueba_indexada.txt

Los resultados pueden cambiar cada vez que se ejecuta el programa, debido a que la creación, eliminación y acceso a los archivos se realizan de manera aleatoria.

## Estadísticas finales

Al finalizar la simulación, el programa muestra:

- Cantidad de archivos creados, eliminados y existentes.
- Cantidad de bloques libres y ocupados.
- Porcentaje de utilización del disco.
- Fragmentación externa final, promedio y máxima.
- Cantidad y promedio de accesos.
- Motivo por el cual terminó la simulación.

Además, mostramos un mapa de los primeros 50 bloques del disco para poder observar cómo quedaron distribuidos los archivos.

## Conclusión

Al realizar esta tarea pudimos entender mejor las diferencias entre los mecanismos de asignación que vimos en clases.

Nos dimos cuenta de que la asignación contigua tiene la ventaja de necesitar un solo acceso, pero puede dejar espacios libres que no pueden ser aprovechados. En cambio, la enlazada permite utilizar estos espacios, aunque requiere recorrer los punteros para acceder a los datos.

Por último, la indexada permite acceder a los bloques sin recorrer los anteriores, pero necesita espacio adicional para almacenar los índices.

Con las pruebas realizadas pudimos observar que cada mecanismo tiene sus propias ventajas y desventajas, dependiendo de lo que se quiera priorizar dentro de un sistema de archivos.

## Video de demostración

En el video mostramos la ejecución del programa utilizando los tres mecanismos de asignación y explicamos los resultados obtenidos en cada uno.

https://youtu.be/6eoRjapHDFE
