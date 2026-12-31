#include <stdint.h>
#include "../include/shell.h"
#include "../include/userlib.h"
#include "../include/palette.h"

#define LOGO_ROWS 8

/* Glifos de bloque definidos en Kernel/include/font.h. */
#define BLOCK_FULL  '\x01'
#define BLOCK_UPPER '\x02'
#define BLOCK_LOWER '\x03'

#ifdef MM_BUDDY
#define MM_NAME "Buddy System"
#else
#define MM_NAME "First-Fit"
#endif

/* Cada '#' es un pixel de 8x8: dos filas del dibujo entran en una linea de texto. */
static const char *logo[LOGO_ROWS] = {
    "##...##..#####...######..######.....#####...######",
    "###.###.##...##.##......##.........##...##.##.....",
    "#######.##...##.##......##.........##...##.##.....",
    "##.#.##.##...##..#####...#####.....##...##..#####.",
    "##...##.#######......##......##....##...##......##",
    "##...##.##...##......##......##....##...##......##",
    "##...##.##...##......##......##....##...##......##",
    "##...##.##...##.######..######......#####..######.",
};

static const uint32_t logo_colors[LOGO_ROWS / 2] = {0xFFD166, 0xFF9F5A, 0xF76F8E, 0xC792EA};

/* Imprime el logo como texto, para que el scroll y el cambio de fuente lo conserven. */
static void printLogo(void){
    for(int row = 0; row < LOGO_ROWS; row += 2){
        char line[64];
        int i;
        for(i = 0; logo[row][i] != '\0'; i++){
            int upper = logo[row][i] == '#';
            int lower = logo[row + 1][i] == '#';
            line[i] = (upper && lower) ? BLOCK_FULL : upper ? BLOCK_UPPER : lower ? BLOCK_LOWER : ' ';
        }
        line[i++] = '\n';
        line[i] = '\0';
        shellPrintColor(line, logo_colors[row / 2]);
    }
}

/* Pantalla de inicio: logo y datos del sistema. */
void shellPrintBanner(void){
    MemStatus st;
    char num[24];

    shellNewline();
    printLogo();
    shellNewline();

    sys_mem_status(&st);
    num_to_str(st.total / KB, num, 10);

    shellPrintColor("kernel x86-64 bare-metal", COLOR_TEXT);
    shellPrintColor("  |  heap ", COLOR_DIM);
    shellPrintColor(num, COLOR_INFO);
    shellPrintColor(" KB", COLOR_INFO);
    shellPrintColor("  |  ", COLOR_DIM);
    shellPrintColor(MM_NAME, COLOR_INFO);
    shellPrintString("\n\n");
}
