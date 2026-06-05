# Guión — Video de Sustentación Lab 4: API de Hilos POSIX (Pthreads)
**Duración total:** ~10 minutos | **Presentadores:** P1 (Presentador 1) y P2 (Presentador 2)

---

## SEGMENTO 1 — Introducción (0:00 – 0:45)

**Pantalla:** Título del laboratorio en una diapositiva o simplemente la terminal lista.

**P1 habla:**

> Buenas, en este video vamos a sustentar el laboratorio 4 de Sistemas Operativos, cuyo tema es la API de hilos POSIX, es decir, Pthreads, en C.
>
> Vamos a cubrir cuatro puntos: primero, cómo paralelizamos el cálculo de pi en `pi_p.c`; segundo, cómo implementamos el arreglo compartido y la sincronización en `fibonacci.c`; tercero, una demostración en vivo de los tres programas; y cuarto, el análisis del speedup que obtuvimos en nuestra máquina.
>
> Arrancamos.

---

## SEGMENTO 2 — Explicación del Código: `pi_p.c` (0:45 – 3:15)

**Pantalla:** Abrir `pi_p.c` en el editor. Resaltar secciones a medida que se mencionan.

**P1 habla:**

> El problema consiste en aproximar pi usando la regla del punto medio sobre la integral de `4 / (1 + x²)` entre 0 y 1. La versión secuencial, `pi_s`, hace ese bucle en un solo hilo. Nuestra tarea fue repartir ese trabajo entre T hilos.

*(Resaltar el struct `ThreadArgs`)*

> Lo primero que hicimos fue definir esta estructura, `ThreadArgs`, con tres campos: `start`, `end` y `n`. `start` y `end` delimitan el sub-rango de iteraciones que le toca a cada hilo, y `n` es el total de intervalos, que necesita cada hilo para calcular `fH`, el ancho de cada rectángulo.

*(Resaltar el bloque `for` de creación de hilos en `main`)*

> En el `main`, recibimos `n` y `T` por línea de comandos. Luego calculamos el tamaño del bloque: `chunk = n / T`. El hilo `i` empieza en `i * chunk` y termina en `(i+1) * chunk`, salvo el último, que toma todo el resto hasta `n`. Así nos aseguramos de no perder ninguna iteración por división entera.

*(Resaltar la función `thread_calc`)*

> Dentro del hilo, cada uno acumula su suma parcial en una variable local, `fSum`. No usamos mutex aquí porque cada hilo escribe en su propia variable: no hay memoria compartida en la fase de cómputo, así que no hay condición de carrera.
>
> Al terminar, el hilo reserva memoria con `malloc` para un `double`, guarda su suma ahí y sale con `pthread_exit` pasando ese puntero como valor de retorno.

*(Resaltar el segundo `for` con `pthread_join`)*

> El `main` entonces espera a cada hilo con `pthread_join`, recoge el puntero al resultado parcial, lo acumula en `total` y libera la memoria. Al final, multiplica por `fH` para obtener pi.
>
> La idea clave de esta estrategia es: dividir el dominio en bloques contiguos, calcular en paralelo sin sincronización, y reducir al final en el hilo principal. Es el patrón clásico de fork-join.

---

## SEGMENTO 3 — Explicación del Código: `fibonacci.c` (3:15 – 5:15)

**Pantalla:** Abrir `fibonacci.c`. Resaltar secciones a medida que se mencionan.

**P2 habla:**

> Ahora pasamos a `fibonacci.c`. Aquí el objetivo no es paralelizar el cómputo, sino practicar cómo un hilo trabajador escribe en un arreglo que le pertenece al hilo principal, sin necesidad de copiar datos.

*(Resaltar el struct `FibArgs`)*

> Definimos la estructura `FibArgs` con dos campos: un puntero `arr` de tipo `long long *` y un entero `n`. Este puntero va a apuntar directamente al arreglo que aloca el `main`.

*(Resaltar el bloque de `main` donde se hace `malloc` y se crea el hilo)*

> En el `main`, recibimos `N` por línea de comandos, reservamos el arreglo con `malloc` y construimos la estructura pasándole el puntero al arreglo. Eso es todo lo que hace el `main` antes de crear el hilo. El arreglo vive en el heap del proceso, así que el hilo trabajador puede acceder a él directamente a través del puntero.
>
> Llamamos a `pthread_create` pasando `&args`, que es la dirección de la estructura local en el stack del `main`. Esto es seguro porque el `main` inmediatamente hace `pthread_join` y bloquea hasta que el hilo termine, así que la estructura no se destruye mientras el hilo la esté usando.

*(Resaltar la función `compute_fibonacci`)*

> El hilo trabajador, `compute_fibonacci`, recibe el puntero, inicializa `arr[0] = 0` y `arr[1] = 1`, y llena el resto con el bucle iterativo clásico. Retorna con `pthread_exit(NULL)` porque no necesita devolver ningún valor.

*(Resaltar el `pthread_join` y el `for` de impresión)*

> El `main` retoma el control después del `join`, y ahora el arreglo ya está lleno. Lo recorre e imprime cada término. Finalmente libera la memoria.
>
> El punto clave aquí es la sincronización: el `pthread_join` actúa como barrera. El `main` no toca el arreglo hasta que el hilo terminó de escribirlo. Sin ese `join`, tendríamos una condición de carrera y los datos podrían estar incompletos o corruptos.

---

## SEGMENTO 4 — Demostración en Vivo (5:15 – 7:30)

**Pantalla:** Terminal. Ejecutar comandos uno por uno, mostrando la salida.

**P2 habla:**

> Vamos a la demostración. Todo está compilado, así que ejecutamos directamente.

*(Ejecutar: `./pi_s`)*
```
./pi_s
```
> Esta es la versión secuencial. Podemos ver el tiempo que tarda con dos mil millones de intervalos: alrededor de 6 segundos. Ese es nuestro tiempo de referencia, Ts.

*(Ejecutar: `./pi_p 2000000000 1`)*
```
./pi_p 2000000000 1
```
> Con un solo hilo, `pi_p` tarda prácticamente lo mismo, apenas un poco menos. El resultado de pi coincide hasta 15 decimales con la versión secuencial.

*(Ejecutar: `./pi_p 2000000000 4`)*
```
./pi_p 2000000000 4
```
> Con 4 hilos, que es el número de núcleos físicos de esta máquina, el tiempo cae a alrededor de 1.6 segundos. Casi 4 veces más rápido. El valor de pi sigue siendo correcto.

*(Ejecutar: `./pi_p 2000000000 8`)*
```
./pi_p 2000000000 8
```
> Con 8 hilos, apenas mejora un poco más: estamos en 1.5 segundos. Ya estamos en el límite de lo que la CPU puede dar para este tipo de carga.

*(Ejecutar: `./fibonacci 15`)*
```
./fibonacci 15
```
> Y aquí está Fibonacci con 15 términos. El hilo trabajador llenó el arreglo y el `main` los imprimió en orden.

---

## SEGMENTO 5 — Análisis de Speedup (7:30 – 9:30)

**Pantalla:** Mostrar `speedup_pi.png` (generado por el notebook). Tenerlo abierto antes de grabar.

**P1 habla:**

> Pasemos al análisis. Esta es la curva de speedup que obtuvimos. En el eje horizontal el número de hilos: 1, 2, 4, 8 y 16. En el eje vertical, el speedup: Ts dividido Tp.

*(Señalar T=2)*

> Con dos hilos llegamos a 1.98. Casi perfecto, eficiencia del 98.9%.

*(Señalar T=4)*

> Con cuatro hilos obtenemos 3.79, eficiencia del 94.9%. Este es el punto óptimo: un núcleo por hilo, sin competencia.

*(Señalar el quiebre en T=8)*

> Aquí está el punto más interesante. Al pasar de 4 a 8 hilos, el speedup solo sube de 3.79 a 4.05. Casi nada. Y la eficiencia se desploma del 94.9% al 50.7%.
>
> ¿Por qué? Esta máquina tiene 4 núcleos físicos y 8 lógicos con Hyper-Threading. El HT ayuda en cargas que mezclan cómputo con accesos a memoria, pero el cálculo de pi es pura aritmética de punto flotante: la FPU está ocupada al 100%. Dos hilos compitiendo por la misma FPU de un núcleo no suman, se bloquean mutuamente.

*(Señalar T=16)*

> Con 16 hilos, speedup 4.09. Prácticamente igual a T=8. Estamos en el mismo cuello de botella. Más hilos que núcleos físicos es contraproducente para esta carga.
>
> Conclusión práctica: para cargas FPU-intensivas, el número óptimo de hilos es igual al número de núcleos físicos, no al de lógicos.

---

## SEGMENTO 6 — Cierre (9:30 – 10:00)

**Pantalla:** Terminal o diapositiva de cierre.

**P2 habla:**

> Para resumir: paralelizamos pi con un patrón fork-join limpio, sin mutex en la fase de cómputo. En Fibonacci demostramos cómo sincronizar acceso a memoria compartida usando `pthread_join` como barrera implícita. Y los resultados confirmaron que el speedup está limitado por los núcleos físicos, no por los lógicos.
>
> Eso es todo. Gracias.

---

## Tabla de tiempos y responsables

| Segmento | Duración | Quién habla |
|---|---|---|
| Introducción | 0:45 | P1 |
| Explicación `pi_p.c` | 2:30 | P1 |
| Explicación `fibonacci.c` | 2:00 | P2 |
| Demostración en vivo | 2:15 | P2 |
| Análisis de Speedup | 2:00 | P1 |
| Cierre | 0:30 | P2 |
| **Total** | **~10:00** | |

---

## Checklist antes de grabar

- [ ] Binarios compilados: `ls -lh pi_s pi_p fibonacci`
- [ ] Notebook ejecutado y gráfico `speedup_pi.png` generado
- [ ] `pi_p.c` y `fibonacci.c` abiertos en el editor con resaltado de sintaxis
- [ ] Cerrar aplicaciones pesadas (el tiempo de `pi_s` varía si la CPU está cargada)
- [ ] Terminal con fuente grande (legible en video)
- [ ] Limpiar pantalla (`clear`) antes de cada sección de demostración
