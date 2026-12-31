#ifndef INTERRUPS_H_
#define INTERRUPS_H_
 
#include <idtLoader.h>
 
void _irq00Handler(void);
void _irq01Handler(void);
void _irq128Handler(void);

// Entradas de las excepciones de la CPU, una por vector
#define CPU_EXCEPTIONS 32
extern const uint64_t exceptionStubs[CPU_EXCEPTIONS];

// Direccion que provoco el ultimo page fault
uint64_t readCR2(void);
 
void _cli(void);
void _sti(void);
void _hlt(void);
void load_idt_asm(void * idtr);
 
void picMasterMask(uint8_t mask);
void picSlaveMask(uint8_t mask);
void haltcpu(void);
 
#endif