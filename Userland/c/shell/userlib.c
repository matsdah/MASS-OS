#include <stdint.h>
#include <stddef.h>
#include "../include/userlib.h"
#include "../include/shell.h"
#include "../include/syscall.h"
#include "../include/palette.h"
#include "../include/test_util.h"

static Command commands[] = {
    {"clear", clear},
    {"printTime", printTime},
    {"printDate", printDate},
    {"registers", registers},
    {"testDiv0", divideByZero},
    {"invOp", invOp},
    {"playBeep", playBeep},
    {"ps", ps},
    {0, 0},
};


RedrawStruct redrawBuffer[REDRAW_BUFF];
uint32_t redrawLength = 0;
void redraw_reset(void){
    redrawLength = 0;
}

void redraw_append_char(char c, uint64_t fd, uint32_t color){
    // Lo que va a un pipe no se ve en pantalla: no hay que redibujarlo
    if(!sys_isatty(fd)){
        return;
    }

    if(redrawLength >= REDRAW_BUFF){
        // drop oldest
        for(uint32_t i = 1; i < redrawLength; i++){
            redrawBuffer[i-1] = redrawBuffer[i];
        }
        redrawLength--;
    }
    redrawBuffer[redrawLength].character = c;
    redrawBuffer[redrawLength].fd = fd;
    redrawBuffer[redrawLength].color = color;
    redrawLength++;
}


/* Convierte un entero sin signo a cadena en la base indicada.
   - value: número a convertir.
   - dest: buffer destino (debe tener espacio suficiente), se escribe NUL-terminated.
   - base: base entre 2 y 16 (por ejemplo 10 para decimal, 16 para hex).
   Retorna la cantidad de caracteres escritos (sin incluir el '\0').
*/
// Convierte entero sin signo a string en base [2..16]
uint64_t num_to_str(uint64_t value, char * dest, int base){
    if(!dest) return 0;
    if(base < 2 || base > 16) base = 10;

    char tmp[65];
    int pos = 0;

    if(value == 0){
        tmp[pos++] = '0';
    } else {
        while(value){
            int d = value % base;
            tmp[pos++] = (d < 10) ? ('0' + d) : ('A' + (d - 10));
            value /= base;
        }
    }

    /* volcar en orden correcto */
    for(int i = 0; i < pos; i++){
        dest[i] = tmp[pos - 1 - i];
    }
    dest[pos] = '\0';
    return (uint64_t)pos;
}

// Reproduce una secuencia corta de beeps
void playBeep(void){
    sys_beep(NOTE_E5, EIGHTH);
    sys_beep(NOTE_DS5, EIGHTH);
    sys_beep(NOTE_E5, EIGHTH);
    sys_beep(NOTE_DS5, EIGHTH);
    sys_beep(NOTE_E5, EIGHTH);
    sys_beep(NOTE_B4, EIGHTH);
    sys_beep(NOTE_D5, EIGHTH);
    sys_beep(NOTE_C5, EIGHTH);
    sys_beep(NOTE_A4, QUARTER);

    sys_beep(NOTE_C4, EIGHTH);
    sys_beep(NOTE_E4, EIGHTH);
    sys_beep(NOTE_A4, EIGHTH);
    sys_beep(NOTE_B4, QUARTER);

    sys_beep(NOTE_E4, EIGHTH);
    sys_beep(NOTE_GS4, EIGHTH);
    sys_beep(NOTE_B4, EIGHTH);
    sys_beep(NOTE_C5, QUARTER);

    sys_beep(NOTE_E4, EIGHTH);
    sys_beep(NOTE_E5, EIGHTH);
    sys_beep(NOTE_DS5, EIGHTH);
    sys_beep(NOTE_E5, EIGHTH);
    sys_beep(NOTE_DS5, EIGHTH);
    sys_beep(NOTE_E5, EIGHTH);
    sys_beep(NOTE_B4, EIGHTH);
    sys_beep(NOTE_D5, EIGHTH);
    sys_beep(NOTE_C5, EIGHTH);
    sys_beep(NOTE_A4, QUARTER);

    sys_beep(NOTE_C4, EIGHTH);
    sys_beep(NOTE_E4, EIGHTH);
    sys_beep(NOTE_A4, EIGHTH);
    sys_beep(NOTE_B4, QUARTER);

    sys_beep(NOTE_E4, EIGHTH);
    sys_beep(NOTE_C5, EIGHTH);
    sys_beep(NOTE_B4, EIGHTH);
    sys_beep(NOTE_A4, QUARTER);
}

// Redibuja la pantalla luego de cambiar el tamaño de fuente.
// Escribe de a un caracter: un buffer local de REDRAW_BUFF desborda el stack de 4 KB del proceso.
void redrawFont(void){
    sys_clear();

    for(uint32_t i = 0; i < redrawLength; i++){
        sys_write_color(redrawBuffer[i].fd, &redrawBuffer[i].character, 1, redrawBuffer[i].color);
    }
}

// Limpia la pantalla
void clear(void){
    sys_clear();
    redraw_reset();
}

// Provoca excepción de división por cero
void divideByZero(void){
    clear();
    int x = 1;
    int y = 0;
    int z;
    z = x / y; // dispara #DE
    (void)z;   // evitar warning de variable no usada (si no se dispara la excepción)
}

void invOp(void){
    gen_invalid_opcode();
}

// Imprime el snapshot de registros (F1 para capturar)
void registers(void){
    char buffer[REGSBUFF];

    if(sys_registers(buffer)){
        shellPrintString(buffer);
    } else{
        shellPrintString("Presione F1 para guardar los registros.\n");
    }
}

// Ajusta hora BCD por offset (0-23)
uint8_t adjustHour(uint8_t hour, int offset){
    int decimalHour = ((hour >> 4) * 10) + (hour & 0x0F);
    decimalHour += offset;

     // Ajustar para que esté en el rango 0-23
    if (decimalHour < 0){
        decimalHour += 24;
    }else{
          if(decimalHour >= 24){
            decimalHour -= 24;
          }
    }

     return ((decimalHour / 10) << 4) | (decimalHour % 10);
}

// Imprime HH:MM:SS o DD/MM/AA desde buffer BCD
void printTimeAndDate(uint8_t* buff, char separator){
    char outBuff[10];

    for(int i = 0; i < 3; i++){
        int value = ((buff[i] >> 4) & 0x0F) * 10 + (buff[i] & 0x0F);
        outBuff[3 * i] = (char)('0' + (value / 10));
        outBuff[3 * i + 1] = (char)('0' + (value % 10));

        if(i < 2){
            outBuff[3 * i + 2] = separator;
        }
    }

    outBuff[8] = '\n';
    outBuff[9] = 0;

    shellPrintString(outBuff);
}

// Imprime hora local (UTC-3)
void printTime(void){
    uint8_t timeBuff[3];
    sys_time(timeBuff);
    timeBuff[0] = adjustHour(timeBuff[0], -3);
    printTimeAndDate(timeBuff, ':');
}

// Cantidad de dias del mes (1-12). El RTC da el año en dos digitos (2000-2099),
// rango en el que son bisiestos todos los multiplos de 4.
static int days_in_month(int month, int year){
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if(month == 2 && year % 4 == 0){
        return 29;
    }
    return days[month - 1];
}

// Imprime fecha local considerando rollover por UTC-3
void printDate(void){
    uint8_t timeBuff[3];
    uint8_t dateBuff[3];

    sys_time(timeBuff);
    sys_date(dateBuff);

    int hour = ((timeBuff[0] >> 4) * 10) + (timeBuff[0] & 0x0F);

    if(hour < 3){
        int day = ((dateBuff[0] >> 4) * 10) + (dateBuff[0] & 0x0F);
        day--;
        
        if(day <= 0){
            int month = ((dateBuff[1] >> 4) * 10) + (dateBuff[1] & 0x0F);
            int year = ((dateBuff[2] >> 4) * 10) + (dateBuff[2] & 0x0F);
            month--;
            
            if(month <= 0){
               month = 12;
               year = (year + 99) % 100;
               dateBuff[2] = ((year / 10) << 4) | (year % 10);
            }

            day = days_in_month(month, year);
            dateBuff[1] = ((month / 10) << 4) | (month % 10);
        }

        dateBuff[0] = ((day / 10) << 4) | (day % 10);
    }

    printTimeAndDate(dateBuff, '/');
}

// Implementaciones mínimas de string para entorno freestanding
// strlen mínimo para entorno freestanding (interno a este módulo)
static size_t strlen(const char *s){
    size_t n = 0;
    if(s == 0) return 0;
    while(s[n] != '\0') n++;
    return n;
}

// strcmp mínimo para entorno freestanding (interno a este módulo)
static int strcmp(const char *a, const char *b){
    if(a == 0 && b == 0){
          return 0;
    }

    if(a == 0){
          return -1;
    }

    if(b == 0){
          return 1;
    }

    while(*a && (*a == *b)){
        a++; 
        b++;
    }

    return (unsigned char)*a - (unsigned char)*b;
}

// putchar sobre STDOUT
uint64_t putchar(char c){
    char buff[1];
    buff[0] = c;
    redraw_append_char(c, STDOUT, COLOR_TEXT);
    return writeAll(STDOUT, buff, 1, COLOR_TEXT);
}

/* Lista de comandos que se spawnean como procesos hijos en vez de
   ejecutarse in-process dentro de la shell. */
static int is_child_command(const char *name){
    static const char *child_cmds[] = {
        "test_mm", "test_processes", "test_prio", "test_sync",
        "mem", "kill", "nice", "block", "loop", "sh", "cat", "wc", "mvar", "filter", "help", NULL
    };
    for(int i = 0; child_cmds[i]; i++)
        if(strcmp(name, child_cmds[i]) == 0)
            return 1;
    return 0;
}

/* Copia tokenizada de src en argv[]. Retorna argc. */
static int parse_args(char *src, char **argv, int max_argv){
    int argc = 0;

    while(src && *src && argc < max_argv){

        while(*src == ' '){
            src++;
        }

        if(*src == '\0'){
            /* Fin de la cadena */
            break;
        }

        argv[argc++] = src;
        
        while(*src && *src != ' '){
            src++;
        }

        if(*src == ' '){
            *src = '\0';
            src++;
        }
    }

    return argc;
}

/* Busca '|' en buff y lo parte en dos comandos.
   Retorna 1 si encontro pipe, 0 si no. */
static int parse_pipe(char *buff, char **left, char **right){
    size_t i;
    for(i = 0; buff[i]; i++){
        if(buff[i] == '|'){
            buff[i] = '\0';
            *left = buff;
            *right = &buff[i + 1];

            size_t l = strlen(*left);
            while(l > 0 && (*left)[l - 1] == ' ')
                (*left)[--l] = '\0';

            while(**right == ' ')
                (*right)++;

            return 1;
        }
    }
    return 0;
}

/* Ejecuta dos comandos conectados por pipe: stdout del izquierdo → stdin del derecho.
   Ambos comandos deben ser procesos hijos (child commands), no built-ins.
   Los procesos se crean BLOCKED (fg=3) para evitar race condition en la redireccion. */
static void handle_pipe(char *left, char *right, int bg){
    int fds[2];
    if(sys_pipe(fds) < 0){
        shellPrintError("Error creando pipe\n");
        return;
    }

    char *left_name = left;
    char *left_args = 0;
    for(size_t i = 0; left[i]; i++){
        if(left[i] == ' '){
            left[i] = '\0';
            size_t j = i + 1;
            while(left[j] == ' ') j++;
            if(left[j] != '\0') left_args = &left[j];
            break;
        }
    }

    char *right_name = right;
    char *right_args = 0;
    for(size_t i = 0; right[i]; i++){
        if(right[i] == ' '){
            right[i] = '\0';
            size_t j = i + 1;
            while(right[j] == ' ') j++;
            if(right[j] != '\0') right_args = &right[j];
            break;
        }
    }

    if(!is_child_command(left_name) || !is_child_command(right_name)){
        shellPrintError("Pipe solo soporta comandos externos\n");
        sys_close((uint64_t)fds[0]);
        sys_close((uint64_t)fds[1]);
        return;
    }

    char *argv1[16] = {0};
    int argc1 = 0;
    if(left_args)
        argc1 = parse_args(left_args, argv1, 15);

    char *argv2[16] = {0};
    int argc2 = 0;
    if(right_args)
        argc2 = parse_args(right_args, argv2, 15);

    /* Arrancan pausados hasta conectar el pipe */
    uint8_t flags = PROC_NEW_GROUP | PROC_PAUSED | (bg ? 0 : PROC_FOREGROUND);

    int64_t pid1 = my_create_process_fg(left_name, (uint64_t)argc1, argv1, flags);
    if(pid1 < 0){
        shellPrintError("Error creando proceso izquierdo\n");
        sys_close((uint64_t)fds[0]);
        sys_close((uint64_t)fds[1]);
        return;
    }

    int64_t pid2 = my_create_process_fg(right_name, (uint64_t)argc2, argv2, flags);
    if(pid2 < 0){
        shellPrintError("Error creando proceso derecho\n");
        sys_kill((uint64_t)pid1);
        sys_close((uint64_t)fds[0]);
        sys_close((uint64_t)fds[1]);
        return;
    }

    sys_pipe_setup((uint64_t)pid1, (uint64_t)fds[1], 1);
    sys_pipe_setup((uint64_t)pid2, (uint64_t)fds[0], 0);

    sys_close((uint64_t)fds[0]);
    sys_close((uint64_t)fds[1]);

    if(!bg){
        sys_tty_mode(TTY_COOKED);
    }
    sys_unblock((uint64_t)pid1);
    sys_unblock((uint64_t)pid2);

    if(!bg){
        my_wait(pid1);
        my_wait(pid2);
        sys_tty_mode(TTY_RAW);
    } else {
        shellPrintString("[");
        char tmp[16];
        num_to_str((uint64_t)pid1, tmp, 10);
        shellPrintString(tmp);
        shellPrintString(", ");
        num_to_str((uint64_t)pid2, tmp, 10);
        shellPrintString(tmp);
        shellPrintString("]\n");
    }
}

/* Busca y ejecuta el comando ingresado. Los tests (test_mm, test_processes,
   test_prio, test_sync) se spawnean como procesos hijos. Si el comando
   termina con '&' se ejecuta en background; sino en foreground con waitpid.
   Soporta pipes entre comandos con '|'. */
void processLine(char *buff, uint32_t *history_len){
    (void)history_len;

    while(*buff == ' '){
        buff++;
    }

    if(strlen(buff) == 0){
        return;
    }

    /* Detectar '&' al final (background) */
    int bg = 0;

    size_t len = strlen(buff);

    if(len > 0 && buff[len - 1] == '&'){

        bg = 1;
        buff[len - 1] = '\0';
        len--;

        while(((len > 0) && (buff[len - 1] == ' '))){
            buff[--len] = '\0';
        }
    }

    /* Detectar '|' para pipes entre comandos */
    char *pipe_left, *pipe_right;
    if(parse_pipe(buff, &pipe_left, &pipe_right)){
        for(size_t i = 0; pipe_right[i]; i++){
            if(pipe_right[i] == '|'){
                shellPrintError("Solo se admite un pipe por linea\n");
                return;
            }
        }
        handle_pipe(pipe_left, pipe_right, bg);
        return;
    }

    /* Separar nombre del comando y argumentos */
    char *args = 0;

    for(size_t i = 0; buff[i]; i++){
        
        if(buff[i] == ' '){
            buff[i] = '\0';
            size_t j = i + 1;

            while(buff[j] == ' '){
                j++;
            }
            
            if(buff[j] != '\0'){
                args = &buff[j];
            }

            break;
        }
    }

    /* ¿Es un comando que se spawnea como proceso hijo? */
    if(is_child_command(buff)){
        if(bg && strcmp(buff, "sh") == 0){
            shellPrintError("sh necesita el teclado: no se puede ejecutar en background\n");
            return;
        }

        char *argv[16] = {0};
        int argc = parse_args(args, argv, 15);

        if(!bg){
            shellPrintString("\b"); /* Ocultar cursor '_' antes de ceder foreground */
            /* La shell anidada maneja su propio eco y edicion: necesita modo raw */
            sys_tty_mode(strcmp(buff, "sh") == 0 ? TTY_RAW : TTY_COOKED);
        }
        int64_t pid = my_create_process_fg(buff, (uint64_t)argc, argv, PROC_NEW_GROUP | (bg ? 0 : PROC_FOREGROUND));
        if(pid < 0){
            shellPrintError("Error creando proceso\n");
        } else if(!bg){
            /* Foreground: esperar a que termine */
            my_wait(pid);
            sys_tty_mode(TTY_RAW);
        } else {
            /* Background: imprimir PID */
            shellPrintString("[");
            char tmp[16];
            num_to_str((uint64_t)pid, tmp, 10);
            shellPrintString(tmp);
            shellPrintString("]\n");
        }
    } else {
        /* Built-in: ejecutar in-process */
        for(int i = 0; commands[i].name != 0; i++){
            if(strcmp(buff, commands[i].name) == 0){
                commands[i].function();
                return;
            }
        }
        shellPrintError("Comando no reconocido! Escriba 'help' para ver los comandos disponibles.\n");
    }
}

static const char *state_names[] = {"FREE", "READY", "RUNNING", "BLOCKED", "ZOMBIE"};
static const uint32_t state_colors[] = {COLOR_DIM, COLOR_INFO, COLOR_OK, COLOR_COMMAND, COLOR_ERROR};

/* Muestra la lista de procesos activos con PID, nombre, prioridad y estado. */ 
void ps(void){
    static ProcessInfo buf[MAX_PROCESSES];
    uint64_t count = sys_ps(buf, MAX_PROCESSES);
    char tmp[24];

    shellPrintColor("PID      PRI  FG  STATE    NAME\n", COLOR_TITLE);
    shellPrintColor("-------  ---  --  -------  --------\n", COLOR_DIM);

    for(uint64_t i = 0; i < count; i++){
        // El separador va aparte para que un PID largo no se pegue a la prioridad
        num_to_str(buf[i].pid, tmp, 10);
        shellPrintPadded(tmp, 7, COLOR_TEXT);
        shellPrintString("  ");

        num_to_str(buf[i].priority, tmp, 10);
        shellPrintPadded(tmp, 5, COLOR_TEXT);

        shellPrintPadded(buf[i].foreground ? "Y" : "N", 4, COLOR_TEXT);

        uint8_t st = buf[i].state;
        shellPrintPadded(st <= 4 ? state_names[st] : "?", 9, st <= 4 ? state_colors[st] : COLOR_DIM);

        shellPrintString(buf[i].name);
        shellPrintString("\n");
    }
}
