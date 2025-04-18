// PillDispenserC
// main.c
#include "statemachine.h"

int main(void) {
	sm_data sm;
	init_statemachine(&sm);

	while (1) {
		run_statemachine(&sm);
	}

	return 0;
}

