# MASS OS

Kernel **x86-64 bare-metal** escrito en C y Assembly: arranca sin ningún sistema operativo debajo y trae su propia shell. Corre en QEMU.

![Shell de MASS OS con la lista de comandos](docs/shell.png)

Trabajo Práctico 2 de Sistemas Operativos, [ITBA](https://www.itba.edu.ar/), construido sobre el kernel de Arquitectura de Computadoras.

## Qué implementa

- **Memoria:** dos administradores intercambiables al compilar, First-Fit y Buddy System.
- **Procesos:** creación, bloqueo y finalización, con ejecución en foreground y background.
- **Scheduler:** Round-Robin con cinco niveles de prioridad.
- **Sincronización:** semáforos con nombre y una MVar nativa para varios lectores y escritores.
- **Comunicación:** pipes anónimos y con nombre, que la shell usa con `|`.
- **Espacio de usuario:** syscalls, shell interactiva y programas propios (`cat`, `wc`, `filter`, `kill`, etc.).

## Requisitos

- QEMU para ejecutar la imagen (`qemu-system-x86_64`)
- Docker Desktop o el daemon Docker en ejecución antes de correr `./create.sh`

---

## Primer uso: crear el contenedor

```bash
./create.sh
```

Descarga la imagen `agodio/itba-so-multiarch:3.1` y crea el contenedor `TP_SO_2` con el directorio actual montado en `/root`.

---

## Compilar

```bash
./compile.sh           # compila con First-Fit (default)
```

### Selección del memory manager

El kernel soporta dos implementaciones de memoria, seleccionables en tiempo de compilación mediante la variable de entorno `MM`:

| Comando | Memory Manager |
|---------|---------------|
| `./compile.sh` | First-Fit (default) |
| `MM=FF ./compile.sh` | First-Fit (explícito) |
| `MM=BUDDY ./compile.sh` | Buddy System |

```bash
# Buddy System + imagen QEMU
MM=BUDDY ./compile.sh
```

> **First-Fit**: lista enlazada de bloques libres; busca el primer bloque que ajuste.
> **Buddy System**: bloques de potencia de 2; divide y fusiona en pares (`buddies`).

---

## Ejecutar

```bash
./run.sh           # QEMU
```

**Permiso denegado en la imagen**: el contenedor corre como root, por lo que el `.qcow2` queda con permisos de root. Si `./run.sh` falla:

```bash
sudo chown $USER Image/x64BareBonesImage.qcow2
```

---

## Shell de usuario

Al bootear se inicia una shell interactiva.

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
| `mvar <esc> <lec>` | `esc`: escritores, `lec`: lectores | Problema lectores/escritores sobre MVar nativa del kernel. |
| `ps` | — | Lista procesos activos con PID, prioridad, estado y foreground. |

### Tests provistos

| Test | Parámetros | Descripción |
|------|-----------|-------------|
| `test_mm <max>` | `max`: bytes máximos | Ciclo infinito de alloc/free; imprime solo si hay error. Debe funcionar con al menos un MM. |
| `test_processes <max>` | `max`: cantidad de procesos | Crea, bloquea, desbloquea y mata procesos dummy cíclicamente. Nota: el enunciado lo llama `test_proc`. |
| `test_prio <target>` | `target`: valor a alcanzar | Crea 3 procesos con distintas prioridades; visualiza diferencias de ejecución. |
| `test_sync <n> <sem>` | `n`: iteraciones, `sem`: 0/1 | Test de condiciones de carrera. Resultado esperado `0` si `sem=1`. Nota: el enunciado especifica 3 params pero la cantidad de pares está hardcodeada en 2. |

---

## Caracteres especiales de la shell

- `&` al final de un comando: ejecuta en **background**. El prompt vuelve inmediatamente.  
  Ejemplo: `loop &`
- `|` entre dos comandos: conecta stdout del primero con stdin del segundo mediante un pipe unidireccional.  
  Ejemplo: `cat | wc`, `filter | cat`

---

## Atajos de teclado

| Atajo | Acción |
|-------|--------|
| `Ctrl + C` | Mata el proceso en **foreground** más reciente (el hijo, no la shell). |
| `Ctrl + D` | Envia EOF (`0x04`) al stdin del proceso foreground. |
| `F1` | Captura snapshot de registros (para luego visualizar con `registers`). |
| `+` / `-` | Aumenta / disminuye tamaño de fuente durante la edicion de línea. |

---

## Ejemplos por fuera de los tests

### Memory Manager
```bash
mem                    # ver estado actual
```

### Procesos y Scheduling
```bash
loop &                 # proceso en background
ps                     # ver procesos activos
kill <pid>             # matar el loop
nice <pid> 5           # subir prioridad
block <pid>            # bloquear/desbloquear
sh                     # shell anidada; exit o Ctrl+D vuelve
```

### Sincronización
```bash
test_sync 100 1        # con semáforos; resultado esperado: 0
test_sync 100 0        # sin semáforos; resultado varia (race condition)
```

### IPC (pipes)
```bash
cat | wc               # contar líneas de lo que se escribe por teclado
filter | cat           # filtrar vocales de stdin
```

---

## Estado de implementación

- **Comandos como procesos reales**: `mem`, `kill`, `nice`, `block`, `loop`, `sh`, `cat`, `wc`, `filter`, `mvar`.
- **Tests como procesos reales**: `test_mm`, `test_processes`, `test_prio`, `test_sync`.
- **Built-ins heredados de Arquitectura de Computadoras**: `clear`, `ps`, `printTime`, `printDate`, `registers`, `testDiv0`, `invOp`, `playBeep`.

---

## Requerimientos faltantes o parcialmente implementados

- El scheduler usa Round-Robin con prioridades fijas (1–5). El MVar implementa anti-starvation via cooldown para evitar bloqueo de escritores de baja prioridad.
- `test_sync` acepta 2 parámetros (`<n> <use_sem>`) en lugar de los 3 del enunciado (`<pairs> <increments> <use_sem>`); la cantidad de pares está hardcodeada en 2.
- Los comandos `clear`, `ps`, `printTime`, `printDate`, `registers`, `testDiv0`, `invOp`, `playBeep` son procesos built-ins, no procesos de usuario. Estas funciones pertenecen al trabajo práctico de la materia Arquitectura de Computadoras, y fue aprobado por el profesor en las 'Office Hours'.

---

## Uso de IA / Fragmentos de código asistidos

Algunas partes del código fueron desarrolladas o modificadas con asistencia de la IA generativa OpenCode y GitHub Copilot. Los cambios fueron revisados manualmente, probados en QEMU y adaptados al contexto del TP.

### Cambios asistidos principales (con commits)

**Corrección de bugs y alineación con referencia de la cátedra:**
- `Userland/c/tests/test_util.c`: distribución uniforme real en `GetUniform()` (eliminó el sesgo de módulo); fix de conteo de caracteres en `printf()`. *(commit `3d57ccb`)*
- `Userland/c/tests/test_sync.c`: firma de `my_process_inc` cambiada a `int64_t` con retorno de error.
- `Userland/c/shell/syscall.c` + `Userland/c/shell/userlib.c`: registro de `test_named_pipe` como proceso hijo.
- `Userland/c/shell/help.c`: corrigió texto de `+`/`-` de "built-in" a "atajo de teclado".

**Estandarización C (`()` -> `(void)`):**
- `Kernel/c/interrupts/idtLoader.c`, `Kernel/c/drivers/keyboardDriver.c`, `Kernel/c/drivers/videoDriver.c`, `Kernel/c/time.c`
- `Userland/c/shell/shell.c`, `Userland/c/shell/userlib.c`

**Modularización del Kernel:**
- `Kernel/Makefile`: reorganización en carpetas (`scheduler/`, `process/`, `semaphore/`, `pipe/`, `interrupts/`, `syscall/`, `lib/`, `sound/`, `kernel/`).

**Modularización de Userland:**
- `Userland/Makefile`: reorganización en carpetas (`tests/`, `shell/`, `commands/`).
- Movimiento de 18 archivos `.c` a sus carpetas correspondientes con actualización de includes.

**Documentación:**
- `README.md`: correcciones (`testMM` -> `test_mm`, descripciones de tests y funciones).
- `AGENTS.md`: actualizaciones de rutas y convenciones.

### Verificación

Todos los cambios asistidos compilaron con `-Wall -Wextra -Werror` sin warnings y fueron ejecutados en QEMU.

---

## Limpiar artefactos

```bash
make clean
```

> Nota: `make` debe ejecutarse **dentro** del contenedor Docker (`TP_SO_2`). En el host usar `./compile.sh`.

---

## Licencia

Este proyecto parte de x64BareBones, de Rodrigo Rearden, y conserva su licencia [BSD de 3 cláusulas](License.txt). El cargador Pure64 incluye su [propia licencia](Bootloader/Pure64/docs/LICENSE.TXT).
