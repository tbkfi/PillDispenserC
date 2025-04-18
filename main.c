// PillDispenserC
// main.c
#include <stdio.h>
#include <stdbool.h>

#include "pico/stdlib.h"
#include "driver/uart.h"
#include "driver/i2c.h"
#include "statemachine.h"


int main(void) {
    stdio_init_all();
	fprintf(stdout, "\n<BOOT>\n");

	sm_data sm;
	while (true) {
		run_statemachine(&sm);
	}
}

