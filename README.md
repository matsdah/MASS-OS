<p align="center">
  <img src="docs/banner.png" alt="MASS OS: kernel x86-64 bare-metal en C y Assembly" width="100%">
</p>

<p align="center">
  <b>Un sistema operativo de 64 bits que arranca sin nada debajo y trae su propia shell.</b><br>
  <a href="#probarlo">Probarlo</a> ·
  <a href="#qué-implementa">Qué implementa</a> ·
  <a href="#arquitectura">Arquitectura</a> ·
  <a href="#referencia-de-la-shell">Comandos</a>
</p>

> **In English:** MASS OS is a bare-metal x86-64 kernel written in C and Assembly, with preemptive multitasking, two memory managers, semaphores, pipes and its own shell. It runs in QEMU. Built for the Operating Systems course at ITBA, Buenos Aires.

![Demo de MASS OS: arranque, help, pipes, ps, mem y mvar](docs/demo.gif)

## Probarlo

Hace falta [Docker](https://www.docker.com/) para compilar y [QEMU](https://www.qemu.org/) (`qemu-system-x86_64`) para ejecutar. Dentro del repositorio:

```bash
./create.sh     # una sola vez: crea el contenedor de compilación
./compile.sh    # compila la imagen
./run.sh        # arranca MASS OS en QEMU
```

Una vez adentro, algunas cosas para probar:

```bash
help | wc            # dos procesos conectados por un pipe
mvar 2 5             # 2 escritores y 5 lectores sincronizados, un color por lector
test_sync 1000 0     # condición de carrera; con 1 en vez de 0, los semáforos la evitan
testDiv0             # una excepción de CPU, con el volcado de registros
```

## Qué implementa

- **Memoria:** dos administradores intercambiables al compilar, First-Fit y Buddy System.
- **Procesos:** creación, bloqueo y finalización, en foreground y background.
- **Scheduler:** Round-Robin con cinco niveles de prioridad.
- **Sincronización:** semáforos con nombre, y sobre ellos una MVar para varios lectores y escritores.
- **Comunicación:** pipes anónimos y con nombre, que la shell usa con `|`.
- **Espacio de usuario:** 41 syscalls, shell interactiva y programas propios (`cat`, `wc`, `filter`, `kill`, etc.).
- **Consola gráfica:** texto a color sobre el framebuffer, con fuente propia de tamaño ajustable.

| Procesos, prioridades y memoria | Una excepción, capturada |
|:---:|:---:|
| ![ps, nice, block y mem](docs/multitasking.png) | ![División por cero con volcado de registros](docs/exception.png) |

## Arquitectura

```mermaid
flowchart TB
    subgraph U["Userland"]
        SH["Shell"] --> CMD["Comandos y tests"]
    end
    U -- "int 0x80" --> SYS["Dispatcher de syscalls"]
    subgraph K["Kernel"]
        SYS --> PROC["Procesos y scheduler"]
        SYS --> MEM["Memoria<br/>First-Fit o Buddy"]
        SYS --> SYNC["Semáforos"]
        SYS --> IO["Descriptores y pipes"]
        SYS --> DRV["Drivers<br/>video, teclado, sonido, reloj"]
        IO --> DRV
        PROC --> MEM
    end
    DRV --> HW["Hardware x86-64 o QEMU"]
    BOOT["Pure64 (bootloader)"] -. "carga" .-> K
```

| Carpeta | Contenido |
|---------|-----------|
| [`Kernel/`](Kernel) | Memoria, procesos, scheduler, semáforos, pipes, interrupciones y drivers |
| [`Userland/`](Userland) | Shell, comandos y tests |
| [`Bootloader/`](Bootloader) | Pure64 y BMFS |
| [`Toolchain/`](Toolchain) | Empaquetador de módulos |

## Compilación

El administrador de memoria se elige con la variable `MM`:

| Comando | Administrador | Cómo funciona |
|---------|---------------|---------------|
| `./compile.sh` | First-Fit (default) | Lista enlazada de bloques libres; usa el primero que alcance. |
| `MM=BUDDY ./compile.sh` | Buddy System | Bloques de potencia de 2 que se dividen y fusionan de a pares. |

<details>
<summary><b>Problemas comunes y limpieza</b></summary>

**Permiso denegado en la imagen.** Si `./run.sh` falla porque el `.qcow2` quedó con permisos de root:

```bash
sudo chown $USER Image/x64BareBonesImage.qcow2
```

**Limpiar artefactos.** `make` se ejecuta dentro del contenedor:

```bash
docker exec -it TP_SO_2 make -C /root clean
```

</details>

## Referencia de la shell

![La shell de MASS OS con la lista de comandos](docs/shell.png)

- `&` al final ejecuta en **background** y devuelve el prompt enseguida: `loop &`
- `|` conecta la salida de un comando con la entrada del siguiente: `help | wc`

| Atajo | Acción |
|-------|--------|
| `Ctrl + C` | Mata el comando en **foreground**: ambos lados de un pipe y los procesos que haya creado. No mata la shell principal. |
| `Ctrl + D` | Envia EOF (`0x04`) al stdin del proceso foreground. En una shell anidada sin texto escrito, la cierra. |
| `F1` | Captura snapshot de registros (para luego visualizar con `registers`). |
| `+` / `-` | Aumenta / disminuye tamaño de fuente durante la edicion de línea. |

<details>
<summary><b>Todos los comandos y tests</b></summary>

### Comandos del sistema

| Comando | Parámetros | Descripción |
|---------|-----------|-------------|
| `help` | — | Lista de comandos disponibles. |
| `clear` | — | Limpia la pantalla. |
| `printTime` | — | Imprime hora actual (UTC-3). |
| `printDate` | — | Imprime fecha actual. |
| `registers` | — | Dump de registros de la ultima excepción (requiere `F1` para capturar). |
| `testDiv0` | — | Dispara excepción #DE (división por cero). |
| `invOp` | — | Dispara excepción #UD (instrucción invalida). |
| `playBeep` | — | Reproduce una melodía por el PC speaker. |
| `mem` | — | Muestra estado de la memoria (total, libre, usada, usada por kernel, cantidad de asignaciones). |
| `kill <pid>` | `pid`: ID del proceso | Termina el proceso indicado. |
| `nice <pid> <prio>` | `pid`: ID, `prio`: 1–5 | Cambia la prioridad del proceso. |
| `block <pid>` | `pid`: ID del proceso | Alterna estado entre BLOCKED y READY. |
| `loop` | — | Imprime su PID periódicamente (busy-wait permitido). |
| `sh` | — | Abre una nueva shell interactiva. |
| `cat` | — | Lee stdin y escribe stdout hasta EOF. |
| `wc` | — | Cuenta líneas, palabras y bytes de stdin. |
| `filter` | — | Filtra vocales (mayúsculas y minúsculas) de stdin. |
| `mvar <esc> <lec>` | `esc`: escritores, `lec`: lectores | Problema lectores/escritores sobre MVar de userland, hecha con semáforos. |
| `ps` | — | Lista procesos activos con PID, prioridad, estado y foreground. |

### Tests provistos

| Test | Parámetros | Descripción |
|------|-----------|-------------|
| `test_mm <max>` | `max`: bytes máximos | Ciclo infinito de alloc/free; imprime solo si hay error. Debe funcionar con al menos un MM. |
| `test_processes <max>` | `max`: cantidad de procesos | Crea, bloquea, desbloquea y mata procesos dummy cíclicamente. Nota: el enunciado lo llama `test_proc`. |
| `test_prio <target>` | `target`: valor a alcanzar | Crea 3 procesos con distintas prioridades; visualiza diferencias de ejecución. |
| `test_sync <n> <sem>` | `n`: iteraciones, `sem`: 0/1 | Test de condiciones de carrera. Resultado esperado `0` si `sem=1`. Nota: el enunciado especifica 3 params pero la cantidad de pares está hardcodeada en 2. |

</details>

<details>
<summary><b>Más ejemplos</b></summary>

#### Memory Manager
```bash
mem                    # ver estado actual
```

#### Procesos y Scheduling
```bash
loop &                 # proceso en background
ps                     # ver procesos activos
kill <pid>             # matar el loop
nice <pid> 5           # subir prioridad
block <pid>            # bloquear/desbloquear
sh                     # shell anidada; Ctrl+C o Ctrl+D vuelven a la anterior
```

#### Sincronización
```bash
test_sync 100 1        # con semáforos; resultado esperado: 0
test_sync 100 0        # sin semáforos; resultado varia (race condition)
```

#### IPC (pipes)
```bash
cat | wc               # contar líneas de lo que se escribe por teclado
filter | cat           # filtrar vocales de stdin
```

</details>

## Sobre el proyecto

Trabajo Práctico 2 de Sistemas Operativos del [ITBA](https://www.itba.edu.ar/), construido sobre el kernel de Arquitectura de Computadoras. El estado de implementación, los requerimientos parciales y el uso de IA están en las [notas del trabajo práctico](docs/trabajo-practico.md).

## Licencia

Este proyecto parte de x64BareBones, de Rodrigo Rearden, y conserva su licencia [BSD de 3 cláusulas](License.txt). El cargador Pure64 incluye su [propia licencia](Bootloader/Pure64/docs/LICENSE.TXT).
