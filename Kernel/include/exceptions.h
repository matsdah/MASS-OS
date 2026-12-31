#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdint.h>

#define ZERO_EXCEPTION_ID 0
#define INVALID_OPCODE_ID 6

uint64_t * exceptionDispatcher(int exception, uint64_t * rsp);
void exceptionHandler(char * msg);
void zeroDivision(void);
void invalidOpcode(void);
typedef void (*Exception)(void);

#endif