# Laboratorio 4 — API de Hilos (Pthreads)

**Curso:** Sistemas Operativos — Universidad de Antioquia  
**Facultad:** Ingeniería de Sistemas  
**Entrega:** 07 de junio de 2026

---

## (a) Integrantes

| Nombre completo | Correo institucional | N° de documento |
|---|---|---|
| Michael Sriven Tabares Tobón | michael.tabares@udea.edu.co | 1036943803 |
| Maria Fernanda Atencia Oliva | mariaf.atencia@udea.edu.co | 1064980223 |

---

## Descripción del proyecto

Este laboratorio implementa dos aplicaciones en C usando la API POSIX de hilos (`pthreads`):

1. **Cálculo de π** — versión serial y versión paralela (Data Parallelism) para medir el Speedup y la Eficiencia según el número de hilos.
2. **Generador de Fibonacci** — un hilo trabajador calcula la secuencia y la deja en memoria compartida; el hilo principal espera con `pthread_join` antes de imprimir.

---

## Estructura del repositorio

```
lab4/
├── pi.c            # Versión serial del cálculo de π
├── pi_p.c          # Versión paralela con Pthreads
├── fibonacci.c     # Generador de Fibonacci con hilo trabajador
├── analisis.ipynb  # Notebook Jupyter con análisis de rendimiento
└── README.md
```

---

## Compilación y ejecución

```bash
# Versión serial de π
gcc -o pi_s pi.c -lm
./pi_s 2000000000

# Versión paralela de π  (n iteraciones, T hilos)
gcc -o pi_p pi_p.c -lpthread -lm
./pi_p 2000000000 4

# Fibonacci  (N primeros términos)
gcc -o fibonacci fibonacci.c -lpthread
./fibonacci 10
```

---

## (b) Documentación de funciones

### `pi.c` — versión serial

| Función | Descripción |
|---|---|
| `double f(double x)` | Evalúa `4 / (1 + x²)`. Su integral de 0 a 1 converge a π. |
| `double CalcPi(int n)` | Aproxima π con la regla del punto medio usando `n` rectángulos. Calcula `fH = 1/n`, itera evaluando `f(fH*(i+0.5))` y retorna `fH * fSum`. |
| `int main(...)` | Recibe `n` por línea de comandos. Mide el tiempo exclusivo de `CalcPi` con `clock_gettime(CLOCK_MONOTONIC)` e imprime π y `Ts`. |

### `pi_p.c` — versión paralela

| Función / Tipo | Descripción |
|---|---|
| `ThreadArgs` (struct) | Empaqueta `start`, `end` y `n` (long) para delimitar el sub-rango de iteraciones de cada hilo. |
| `double f(double x)` | Idéntica a la de `pi.c`. |
| `void *thread_calc(void *arg)` | Función de hilo. Calcula la suma parcial de su sub-rango en una **variable local** (sin mutex). Reserva un `double` con `malloc`, almacena el resultado y lo retorna via `pthread_exit`. |
| `int main(...)` | Recibe `n` y `T`. Divide `[0, n-1]` en `T` sub-rangos (el último absorbe el residuo de `n/T`). Crea los hilos, recoge los parciales con `pthread_join`, suma y multiplica por `fH`. Mide `Tp` incluyendo create + join. |

### `fibonacci.c`

| Función / Tipo | Descripción |
|---|---|
| `FibArgs` (struct) | Contiene `long long *arr` (puntero al arreglo compartido en el heap) y `int n`. |
| `void *compute_fibonacci(void *arg)` | Hilo trabajador. Inicializa `arr[0]=0`, `arr[1]=1` y llena el resto con `arr[i] = arr[i-1] + arr[i-2]`. Termina con `pthread_exit(NULL)`. |
| `int main(...)` | Recibe `N`, hace `malloc` del arreglo, crea el hilo trabajador pasando `&args`, bloquea con `pthread_join`, imprime la secuencia y libera la memoria. |

---

## (c) Problemas encontrados y soluciones

**1. División entera del rango con residuo**  
Al hacer `chunk = n / T`, si `n` no es múltiplo exacto de `T`, las últimas iteraciones se perdían.  
**Solución:** el último hilo usa `end = n` en lugar de `(T)*chunk`.

**2. Retorno de un `double` desde el hilo**  
`pthread_exit` solo acepta `void*`; no es posible pasar un `double` directamente.  
**Solución:** se reserva memoria con `malloc` dentro del hilo, se guarda el resultado y `main` lo libera con `free` tras `pthread_join`.

**3. Alta contención si se usa mutex dentro del bucle**  
El enunciado prohíbe mutex en el loop porque serializa el acceso y elimina el beneficio del paralelismo.  
**Solución:** cada hilo acumula en una variable local y solo escribe el resultado una vez al terminar.

---

## (d) Pruebas realizadas

### Corrección numérica de π

```
$ ./pi_s 1000000
pi = 3.141592653589764    Ts = 0.003415 s

$ ./pi_p 1000000 4
pi = 3.141592653589876    Tp = 0.001329 s
```

Ambas versiones convergen al mismo valor (diferencia < 1e-12, debida al orden de las sumas en punto flotante).

### Escalabilidad paralela (n = 2 000 000 000, CPU: AMD Ryzen 3 PRO 4350G — 4 núcleos físicos / 8 lógicos)

| N (Hilos) | Tp (s)   | Speedup (Ts/Tp) | Eficiencia (S/N) |
|:---------:|:--------:|:---------------:|:----------------:|
| —serial—  | 6.079109 | 1.0000          | —                |
| 1         | 5.999557 | 1.0132          | 1.0132           |
| 2         | 3.074784 | 1.9770          | 0.9885           |
| 4         | 1.602043 | 3.7947          | 0.9487           |
| 8         | 1.500144 | 4.0523          | 0.5065           |
| 16        | 1.485017 | 4.0934          | 0.2558           |

### Fibonacci

```
$ ./fibonacci 15
F(0)  = 0       F(5)  = 5       F(10) = 55
F(1)  = 1       F(6)  = 8       F(11) = 89
F(2)  = 1       F(7)  = 13      F(12) = 144
F(3)  = 2       F(8)  = 21      F(13) = 233
F(4)  = 3       F(9)  = 34      F(14) = 377
```

Coincide con la secuencia de Fibonacci estándar iniciando en 0.

---

## (g) Conclusiones

1. La paralelización con Pthreads reduce significativamente el tiempo de cómputo en tareas CPU-bound, logrando un Speedup de **3.79×** con 4 hilos (uno por núcleo físico) en el cálculo de π.

2. El Speedup real es siempre inferior al ideal (lineal) debido al overhead de `pthread_create`, `pthread_join` y la asignación dinámica de resultados; con 1 hilo este overhead es solo ~80 ms sobre 6 s de cómputo (1.3 %).

3. El Speedup se estanca en ≈ 4× al superar los 4 núcleos físicos porque los hilos lógicos adicionales (Hyper-Threading) comparten recursos de ejecución FPU y no aportan paralelismo real para este tipo de carga.

4. La eficiencia colapsa drásticamente al superar los núcleos físicos: pasa de **94.9 %** con T=4 a **50.7 %** con T=8 y **25.6 %** con T=16, indicando que aumentar hilos más allá del hardware físico es contraproducente.

5. `pthread_join` actúa como barrera de sincronización que garantiza que el hilo principal no lea datos producidos por un trabajador antes de que este haya terminado, evitando condiciones de carrera sin necesidad de mutex.

6. La estrategia de Data Parallelism (partir el espacio de iteraciones en sub-rangos independientes) es óptima cuando las iteraciones no tienen dependencias entre sí, como en la integración numérica del cálculo de π.

---

## (e) Video de sustentación

> **Enlace:** *(agregar link del video aquí)*

Duración: ~10 minutos. Contenido:
1. Estrategia de paralelización en `pi_p.c`.
2. Paso del arreglo compartido y sincronización en `fibonacci.c`.
3. Demostración en vivo de `pi_s`, `pi_p` y `fibonacci`.
4. Gráfico de Speedup y conclusiones de rendimiento.

---

## (h) Notebook de análisis

El archivo `analisis.ipynb` contiene:
- Celdas de código que ejecutan `./pi_s` y `./pi_p` automáticamente y extraen los tiempos.
- Tabla de métricas (Tp, Speedup, Eficiencia) generada con pandas.
- Gráfico de líneas: Speedup real vs Speedup ideal (N Hilos vs Speedup).
- Análisis textual de resultados con valores reales del sistema.

Para ejecutar el notebook:
```bash
cd lab4
.venv/bin/jupyter notebook analisis.ipynb
```

---
## Video explicativo

https://drive.google.com/file/d/1l82igyjB7EvN3uNDrXNWdnc-bun6lJaA/view?usp=sharing

## (f) Manifiesto de Transparencia — Uso de IA Generativa

En el desarrollo de esta práctica se utilizó **Claude (Anthropic)** como apoyo en los siguientes puntos:

- **Generación inicial de los tres archivos C** (`pi.c`, `pi_p.c`, `fibonacci.c`) a partir de la descripción del enunciado.
- **Estructura y celdas del notebook** `analisis.ipynb`.
- **Redacción base de este README** (documentación, conclusiones y estructura).

Todo el código fue revisado, compilado y ejecutado por los integrantes del grupo. Los tiempos de la tabla de resultados provienen de ejecuciones reales en la máquina del grupo.

# lab4-SO
