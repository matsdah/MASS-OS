#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdint.h>

#define PAGE_FAULT_ID 14

uint64_t * exceptionDispatcher(int exception, uint64_t * rsp);

#endif