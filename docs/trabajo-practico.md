# MASS OS: notas del trabajo práctico

Trabajo Práctico 2 de Sistemas Operativos, ITBA. [Volver al README](../README.md).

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
