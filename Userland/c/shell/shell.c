#include "shell.h"
#include "userlib.h"
#include "syscall.h"
#include "palette.h"

static int cursorVisible = 0;

static void showCursor(void){
    if(!cursorVisible){
        char cursor = CURSOR;
        sys_write_color(STDOUT, &cursor, 1, COLOR_ACCENT);
        cursorVisible = 1;
    }
}

static void hideCursor(void){
    if(cursorVisible){
        char backspace = '\b';
        sys_write(STDOUT, &backspace, 1);
        cursorVisible = 0;
    }
}

// Bucle principal de la shell de usuario. Con exitOnEof termina al acabarse la
// entrada (shell anidada); la principal no tiene a donde volver y sigue.
void shell_run(int exitOnEof){
    shellPrintString("Escriba ");
    shellPrintColor("help", COLOR_COMMAND);
    shellPrintString(" para listar comandos.\n\n");

    char buff[BUFF_LENGTH];
    while(1){
        shellPrintColor("mass> ", COLOR_ACCENT);
        showCursor();
        int got = shellReadLine(buff, BUFF_LENGTH, exitOnEof);
        hideCursor();
        shellNewline();
        if(!got){
            return;
        }
        processLine(buff, 0);
    }
}

int main(void){
    clear();
    shellPrintBanner();
    shell_run(0);
    return 0;
}

// Lee una línea desde teclado con cursor parpadeante. Retorna 0 si se acabó la
// entrada (Ctrl+D, o un pipe cerrado) y exitOnEof está activo; si no, 1.
int shellReadLine(char * buffer, uint64_t max, int exitOnEof){
    char c;
    uint32_t idx = 0;
    uint64_t lastBlink = sys_ticks();
    const uint64_t blinkInterval = 9; // ~0.5s si 18 ticks ~ 1s

    // Asegurar que el cursor esté visible al iniciar la lectura
    showCursor();

    while(1){
        uint64_t n = sys_read(0, &c, 1);
        if(n == 1){
            if(c == '\n'){
                break;
            }

            if(c == '\b'){
                if(idx > 0){
                    idx--;
                    hideCursor();               // remover cursor '_'
                    shellPutchar('\b', STDOUT); // borrar último carácter
                    showCursor();               // volver a dibujar cursor
                }
            } else if(c == '+'){
                // Aumentar fuente y redibujar contenido
                hideCursor();
                sys_increase_fontsize();
                redrawFont();
                showCursor();
            } else if(c == '-'){
                // Disminuir fuente y redibujar contenido
                hideCursor();
                sys_decrease_fontsize();
                redrawFont();
                showCursor();
            } else if((unsigned char)c >= ' '){ // ignorar caracteres de control (ESC, TAB)
                if(idx + 1 < max){ // dejar lugar para terminador NUL
                    buffer[idx++] = c;
                    hideCursor();
                    shellPutchar(c, STDOUT);
                    showCursor();
                }
            }

            // Reiniciar temporizador de parpadeo tras cualquier input
            lastBlink = sys_ticks();
        } else if(n == 0 && exitOnEof && idx == 0){
            return 0;
        } else if(n == 0 && exitOnEof && !sys_isatty(0)){
            break; // última línea de un pipe, sin '\n': ejecutarla
        } else {
            // Sin input: gestionar parpadeo
            uint64_t now = sys_ticks();
            if(now - lastBlink >= blinkInterval){
                if(cursorVisible){
                    hideCursor();
                } else {
                    showCursor();
                }
                lastBlink = now;
            }
        }
    }

    buffer[idx] = 0;
    return 1;
}

// Imprime una cadena en STDOUT
void shellPrintString(char *str){
    if(str == 0){
        return;
    }
    for(uint32_t i = 0; str[i] != '\0'; i++){
        shellPutchar(str[i], STDOUT);
    }
}

// Escribe 'count' bytes completos. Si el destino es un pipe lleno el kernel bloquea
// al proceso y devuelve -1 al despertarlo: hay que reintentar o se pierden datos.
// Corta si el destino ya no acepta mas (0: pipe sin lectores).
uint64_t writeAll(uint64_t fd, const char *buf, uint64_t count, uint32_t color){
    uint64_t done = 0;
    while(done < count){
        uint64_t n = sys_write_color(fd, buf + done, count - done, color);
        if(n == (uint64_t)-1){
            continue;
        }
        if(n == 0){
            break;
        }
        done += n;
    }
    return done;
}

// Escribe un caracter con color, registrandolo antes en el redraw buffer
static void putcharColor(char c, uint64_t fd, uint32_t color){
    redraw_append_char(c, fd, color);
    writeAll(fd, &c, 1, color);
}

// Escribe un caracter en el descriptor indicado
void shellPutchar(char c, uint64_t fd){
    putcharColor(c, fd, COLOR_TEXT);
}

// Escribe 'count' bytes en STDOUT
void shellWrite(const char *buf, uint64_t count){
    for(uint64_t i = 0; i < count; i++){
        shellPutchar(buf[i], STDOUT);
    }
}

// Imprime una cadena en STDOUT con el color indicado
void shellPrintColor(const char *str, uint32_t color){
    for(uint32_t i = 0; str != 0 && str[i] != '\0'; i++){
        putcharColor(str[i], STDOUT, color);
    }
}

// Imprime un mensaje de error
void shellPrintError(const char *str){
    shellPrintColor(str, COLOR_ERROR);
}

// Imprime una cadena completando con espacios hasta 'width' columnas
void shellPrintPadded(const char *str, uint32_t width, uint32_t color){
    uint32_t len = 0;
    while(str[len] != '\0'){
        len++;
    }
    shellPrintColor(str, color);
    for(; len < width; len++){
        shellPutchar(' ', STDOUT);
    }
}

// Salto de línea
void shellNewline(void){
    shellPutchar('\n', STDOUT);
}