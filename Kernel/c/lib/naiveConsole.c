#include "naiveConsole.h"

// Convierte value a texto en la base dada; retorna la cantidad de digitos
uint32_t uintToBase(uint64_t value, char * buff, uint32_t base){
	char *p = buff;
	char *p1, *p2;
	uint32_t digits = 0;

	do{
		uint32_t remainder = value % base;
		*p++ = (remainder < 10) ? remainder + '0' : remainder + 'A' - 10;
		digits++;
	}

	while (value /= base);

	// Terminate string in buffer.
	*p = 0;

	//Reverse string in buffer.
	p1 = buff; // corregido: invertir el buffer de salida, no el global
	p2 = p - 1;
	while (p1 < p2){
		char tmp = *p1;
		*p1 = *p2;
		*p2 = tmp;
		p1++;
		p2--;
	}

	return digits;
}