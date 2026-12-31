#include "../include/exceptions.h"
#include "../include/videoDriver.h"
#include "../include/palette.h"
#include "../include/keyboardDriver.h"
#include "../include/interrupts.h"
#include "../include/naiveConsole.h"
#include "../include/process.h"
#include <stdint.h>

// Mensaje de cada vector; los que no figuran usan uno generico
static const char * const exceptionMessage[CPU_EXCEPTIONS] = {
	[0]  = "zeroDivision Exception!",
	[3]  = "breakpoint Exception!",
	[6]  = "invalidOpcode Exception!",
	[8]  = "doubleFault Exception!",
	[12] = "stackFault Exception!",
	[13] = "generalProtection Exception!",
	[PAGE_FAULT_ID] = "pageFault Exception!"
};

// regsArray es llenado por la ISR (asm/interrupts.asm) al ocurrir una excepción

static void printHex64(uint64_t val){
	char buff[32];
	// convertir a hex con padding a 16 dígitos
	char tmp[32];
	uint32_t n = uintToBase(val, tmp, 16);
	uint32_t pad = (n < 16) ? (16 - n) : 0;
	uint32_t k = 0;
	for(uint32_t i = 0; i < pad; i++){
		buff[k++] = '0';
	}

	for(uint32_t i = 0; i < n; i++){
		buff[k++] = tmp[i];
	}
	
	buff[k] = 0;
	videoPrint(buff, COLOR_TEXT);
}

static void exceptionHandler(int exception);

static void printRegistersSnapshot(void){
	const char * regs[] = {
		"RAX: 0x", "RBX: 0x", "RCX: 0x", "RDX: 0x", "RBP: 0x", "RDI: 0x", "RSI: 0x",
		"R8 : 0x", "R9 : 0x", "R10: 0x", "R11: 0x", "R12: 0x", "R13: 0x", "R14: 0x", "R15: 0x",
		"RIP: 0x", "CS : 0x", "RFL: 0x", "RSP: 0x", "SS : 0x"
	};

	for(int i = 0; i < 20; i++){
		videoPrint(regs[i], COLOR_DIM);
		printHex64(regsArray[i]);
		newLine();
	}
}

// Informa la excepción. Retorna el RSP con el que debe continuar la CPU
// (ver process_recover)
uint64_t * exceptionDispatcher(int exception, uint64_t * rsp){
	exceptionHandler(exception);

	// El handler habilita interrupciones para esperar ENTER
	_cli();
	return process_recover(rsp);
}

// Mensaje de error y espera a ENTER para continuar. Un proceso en background no
// espera: el teclado es de la shell.
static void exceptionHandler(int exception){
	const char * msg = exceptionMessage[exception];
	if(msg == 0){
		msg = "cpu Exception!";
	}
	uint64_t faultAddress = readCR2();
	PCB * current = process_current();

	newLine();
	videoPrint(msg, COLOR_ERROR);
	newLine();
	if(exception == PAGE_FAULT_ID){
		videoPrint("Direccion: 0x", COLOR_DIM);
		printHex64(faultAddress);
		newLine();
	}
	videoPrint("Snapshot de registros:", COLOR_TEXT);
	newLine();
	printRegistersSnapshot();

	if(current == 0 || !current->foreground){
		return;
	}

	videoPrint("Presiona ENTER para continuar...", COLOR_TEXT);
	newLine();

	_sti();
	int c;

	do{
		_hlt();
	}while((c = getFromBuffer()) != '\n');

	newLine();
}