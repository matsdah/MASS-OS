#include <stdint.h>
#include "../include/shell.h"
#include "../include/userlib.h"
#include "../include/test_util.h"
#include "../include/palette.h"

#define NAME_WIDTH 28

typedef struct {
    const char *name;           /* NULL: la entrada es un titulo de seccion. */
    const char *description;
} HelpEntry;

static const HelpEntry entries[] = {
    {0, "Sistema"},
    {"help", "muestra la lista de comandos."},
    {"clear", "limpia la pantalla. (built-in)"},
    {"sh", "nueva shell."},
    {"printTime", "imprime la hora actual. (built-in)"},
    {"printDate", "imprime la fecha actual. (built-in)"},
    {"playBeep", "reproduce una melodia. (built-in)"},
    {"+ / -", "agranda / achica la fuente (atajo de teclado)."},

    {0, "Procesos"},
    {"ps", "lista de procesos activos. (built-in)"},
    {"loop", "imprime PID periodicamente."},
    {"kill <pid>", "termina el proceso indicado."},
    {"nice <pid> <prio>", "cambia prioridad (1-5)."},
    {"block <pid>", "alterna estado BLOCKED/READY."},

    {0, "Memoria y sincronizacion"},
    {"mem", "muestra estado de la memoria."},
    {"mvar <esc> <lec>", "MVar: escritores/lectores sincronizados."},

    {0, "Texto y pipes (ej: help | wc)"},
    {"cat", "copia stdin a stdout."},
    {"wc", "cuenta lineas, palabras y bytes de stdin. CTRL + D para finalizar."},
    {"filter", "filtra vocales del stdin."},

    {0, "Excepciones"},
    {"registers", "imprime los registros capturados con F1. (built-in)"},
    {"testDiv0", "division por cero. (built-in)"},
    {"invOp", "instruccion invalida. (built-in)"},

    {0, "Tests (agregar & para background)"},
    {"test_mm <max>", "test de memory manager."},
    {"test_processes <max>", "test de procesos."},
    {"test_prio <target>", "test de prioridades."},
    {"test_sync <n> <sem>", "test de sincronizacion."},
};

int64_t help(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    for(uint32_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++){
        if(entries[i].name == 0){
            shellPrintColor(entries[i].description, COLOR_TITLE);
        } else {
            shellPrintString("  ");
            shellPrintPadded(entries[i].name, NAME_WIDTH, COLOR_COMMAND);
            shellPrintString((char *)entries[i].description);
        }
        shellNewline();
    }

    return 0;
}
