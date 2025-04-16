#include <stdio.h>
#include <stdbool.h>

#include "pico/stdlib.h"
#include "driver/uart.h"
#include "driver/i2c.h"
#include "statemachine.h"
#include "statemachine.c"

struct {
	sm_state state;
	bool calibrated;
	bool calibration_fail;
	bool drop_fail;
	uint gear_current;

} smData;


int main(void) {
    stdio_init_all();
	fprintf(stdout, "\n<BOOT>\n");

	while (true) {
		switch (smData.state) {
			case (stINIT):
				if (stInit()) smData.state = stWAIT;
				break;
			case (stWAIT):
				if (stUncalib()) smData.state = stCALIB;
				break;
			case (stCALIB):
				if (stCalib()) {
					smData.state = stREADY;
				}
				else {
					smData.state = stCalibFail;
				}
				break;
			case (stReady):
				break;
			case (stReady):
				break;
				stOper,		// Dispensing pills
		}
	}
}

