# Tarea 3 - Sistemas Operativos

Universidad Diego Portales 

## Integrantes

- Camila Celis
- Gonzalo Letelier

## Descripción de la tarea

Para esta tarea desarrollamos un programa que simula el funcionamiento de un disco utilizando los tres mecanismos de asignación de archivos vistos en clases: contigua, enlazada e indexada.

La idea es poder observar las diferencias entre estos mecanismos al momento de crear, eliminar y acceder a los archivos, teniendo en cuenta el espacio disponible y la fragmentación del disco.

## Compilación y ejecución

Realizamos la tarea en Ubuntu utilizando C++17.

Para compilar el programa se debe ejecutar:

```
make
```

También se puede compilar directamente con:

```
g++ -Wall -Wextra -std=c++17 main.cpp -o simulador -lpthread
```

Para ejecutar el programa:

```
./simulador
```

Además, agregamos un modo rápido que nos permitió realizar las pruebas sin tener que esperar los tiempos reales de cada simulación.

```
./simulador --rapido
```

## Datos de entrada

Al ejecutar el programa se solicita:

- Tamaño del disco en MB.
- Tamaño de los bloques en KB.
- Tamaño mínimo de los archivos en KB.
- Tamaño máximo de los archivos en KB.
- Tipo de asignación (1, 2 o 3).

Antes de comenzar se comprueba que los datos ingresados sean válidos.

## Mecanismos de asignación

### 1. Contigua

Para este mecanismo utilizamos First-fit, ya que buscamos el primer espacio consecutivo que sea suficiente para almacenar un archivo.

Su ventaja es que podemos acceder directamente al bloque que necesitamos. Sin embargo, podemos tener problemas de fragmentación externa al eliminar archivos.

### 2. Enlazada

En este caso los bloques de un archivo no necesitan estar juntos, ya que cada bloque tiene un puntero que indica la ubicación del siguiente.

Consideramos 4 bytes por puntero, por lo que estos también ocupan parte del espacio disponible.

Para acceder a un bloque debemos recorrer los anteriores hasta llegar al bloque solicitado.

### 3. Indexada

En este mecanismo reservamos un bloque adicional por archivo, el cual contiene las referencias a los bloques de datos.

Cada referencia ocupa 4 bytes. Para acceder a los datos necesitamos dos accesos, uno al bloque índice y otro al bloque correspondiente.

También consideramos la cantidad máxima de referencias que pueden almacenarse dentro del bloque índice.

## Funcionamiento del programa

Representamos el disco mediante un vector que nos permite llevar un registro de los bloques libres y ocupados, sin necesidad de crear archivos físicamente.

Cada dos segundos se crea un archivo de tamaño aleatorio dentro del rango ingresado.

Desde el segundo 30, cada cinco segundos se elimina un archivo aleatorio y se realiza un acceso a una posición lógica de algún archivo existente.

Cuando estas operaciones coinciden, decidimos realizar primero la eliminación, luego el acceso y finalmente la creación.

El programa termina cuando no se puede almacenar un nuevo archivo, ya sea por falta de espacio o por fragmentación externa en el caso de la asignación contigua.

## Funciones principales

| Función | Para qué se utiliza |
|---|---|
| configure | Ingresar y validar los datos. |
| allocateContiguous | Asignar bloques consecutivos. |
| allocateLinked | Asignar bloques mediante punteros. |
| allocateIndexed | Asignar bloques utilizando un índice. |
| createFile | Crear un archivo. |
| createRandomFile | Generar archivos de tamaño aleatorio. |
| deleteFile | Eliminar un archivo y liberar sus bloques. |
| deleteRandomFile | Eliminar un archivo aleatoriamente. |
| accessRandomFile | Acceder a una posición lógica y obtener su ubicación física. |
| getSpaceInfo | Obtener información del espacio libre y la fragmentación. |
| displayStatistics | Mostrar los resultados finales. |
| runSimulation | Controlar los tiempos y eventos de la simulación. |

## Fragmentación externa

Para calcular la fragmentación externa consideramos la cantidad de bloques libres y el tamaño del mayor segmento libre consecutivo.

Utilizamos la siguiente fórmula:

F = (1 - mayor segmento libre / total de bloques libres) * 100

Si no existen bloques libres, consideramos que el valor de esta métrica es cero.

En la asignación enlazada e indexada los espacios separados pueden ser utilizados, a diferencia de la asignación contigua.

## Decisiones tomadas

Durante el desarrollo decidimos considerar lo siguiente:

- Utilizar 1024 KB por cada MB y 1024 bytes por cada KB.
- Utilizar punteros y referencias de 4 bytes.
- Utilizar First-fit para la asignación contigua.
- Limitar el disco a un máximo de un millón de bloques para evitar un consumo excesivo de memoria.
- Limitar el tamaño del disco a 1.048.576 MB.
- Utilizar un bloque índice por archivo.
- Validar que el tamaño del disco sea divisible por el tamaño de los bloques.
- Utilizar chrono para controlar los tiempos de la simulación.
- Agregar un modo rápido para facilitar las pruebas.

## Resultados y pruebas

Realizamos distintas pruebas para comprobar el funcionamiento de los tres mecanismos.

Para una prueba con un disco de 1 MB, bloques de 4 KB y archivos de 48 KB obtuvimos los siguientes resultados:

| Resultado | Contigua | Enlazada | Indexada |
|---|---:|---:|---:|
| Archivos creados | 26 | 23 | 23 |
| Archivos eliminados | 5 | 4 | 4 |
| Bloques ocupados | 252 | 247 | 247 |
| Utilización del disco | 98,44% | 96,48% | 96,48% |
| Promedio de accesos | 1 | 7,75 | 2 |

También realizamos pruebas con tamaños de archivos variables, entradas incorrectas, bloques no consecutivos y fragmentación externa.

Para comprobar los tiempos utilizamos el comando time, obteniendo una duración real de 54,006 segundos para una simulación de 54 segundos.

Dejamos los registros de algunas de nuestras pruebas en los archivos prueba_enlazada.txt y prueba_indexada.txt.

Los resultados pueden variar en cada ejecución debido a que los tamaños, las eliminaciones y los accesos se generan aleatoriamente.

## Estadísticas finales

Al terminar el programa se muestra la cantidad de archivos creados y eliminados, el espacio libre y ocupado, la utilización del disco, la fragmentación externa y el promedio de accesos.

Además, se muestra un mapa de los primeros 50 bloques y el motivo por el cual terminó la simulación.

## Conclusión

Mediante esta tarea pudimos observar de manera práctica las diferencias entre los mecanismos de asignación vistos en clases.

La asignación contigua tiene un menor costo de acceso, pero presenta problemas de fragmentación externa. Por otro lado, la enlazada permite utilizar bloques separados, aunque requiere recorrer los punteros. Finalmente, la indexada permite acceder a los bloques sin recorrer los anteriores, pero necesita espacio adicional para el índice.

## Video de demostración

https://youtu.be/6eoRjapHDFE?si=P_QGIaYGT7g6ucEj
