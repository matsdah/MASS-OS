#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>

#define CURSOR '_'
#define STDIN  0
#define STDOUT 1
#define TTY_RAW   0
#define TTY_COOKED 1
#define BUFF_LENGTH 100

typedef void (*Runnable)(void);

typedef struct Command{
     char* name;
     Runnable function;
} Command;

void shellPrintString(char *str);
void shellPrintColor(const char *str, uint32_t color);
void shellPrintError(const char *str);
void shellPrintPadded(const char *str, uint32_t width, uint32_t color);
void shellPrintBanner(void);
void shellPutchar(char c, uint64_t fd);
void shellWrite(const char *buf, uint64_t count);
void shellNewline(void);
int shellReadLine(char * buffer, uint64_t max, int exitOnEof);
void shell_run(int exitOnEof);

#endif