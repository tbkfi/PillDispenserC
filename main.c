// PilldispenserC 
// SI-E Project
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "hardware/adc.h"


int main(void) {
    stdio_init_all();

	fprintf(stdout, "\n<BOOT>\n");
	while (true) {
		printf("Running...\n");
		sleep_ms(5000);
	}
}

