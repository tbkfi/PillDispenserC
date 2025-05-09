// PILLDISPENSERC
// statemachine.c
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"

#include "statemachine.h"
#include "utility.h"
#include "driver/iuart.h"
#include "driver/i2c.h"


static bool pill_dropped = false;

static void handler_piezo(uint gpio, uint32_t event_mask) {
// Set pill_droppd as true upon piezo signal.
// Reset to FALSE after use!
	pill_dropped = true;
}


void init_statemachine(sm_data *data) {
// Set default values for statemachine
	data->magic = SM_MAGIC;
	data->state = STATE_INIT;
	data->stepper_index = 0;
	data->rev_step_total = 0;
	data->rev_step_current = 0;
	data->pill_slot = 0;
	data->time_prev_pill = 0;
	data->led_last_trigger = 0;
	data->network_joined = false;
	data->turning = false;
}

void run_statemachine(sm_data *data) {
// Run the statemachine
	switch (data->state) {
		case STATE_INIT:
			data->state = state_init(data);
			break;
		case STATE_UNCALIB:
			data->state = state_uncalib(data);
			break;
		case STATE_CALIB:
			data->state = state_calib(data);
			break;
		case STATE_CALIBF:
			data->state = state_calibf(data);
			break;
		case STATE_READY:
			data->state = state_ready(data);
			break;
		case STATE_OPER:
			data->state = state_oper(data);
			break;
		case STATE_DROPF:
			data->state = state_dropf(data);
			break;
	}
}

static sm_state_t state_init(sm_data *data) {
// Initialise device and components
	stdio_init_all();
	fprintf(stdout, "\n<BOOT (PILLDISPENSER)>\n");

	init_led();
	init_sw();
	
	// Button
	gpio_init(PIN_SW2);
	gpio_set_dir(PIN_SW2, GPIO_IN);
	gpio_pull_up(PIN_SW2);

	// Stepper, Optofork, Piezo
	init_stepper();
	init_piezo();
	init_optofork();

	// UART & I2C
    	iuart_setup(IUART_NUM, IUART_TX_PIN, IUART_RX_PIN, IUART_BAUDRATE);
	init_i2c();

	// Attempt to join LoRaWAN network (3 attempts)
	bool netjoin = false;
	int netjoin_attempts = 3;
	data->network_joined = false;
	for (int i = 0; i < netjoin_attempts && !netjoin; i++) {
		fprintf(stdout, "[INIT] Netjoin attempt %d/%d ...\n", i+1, netjoin_attempts);
		if (lora_connect_to_network()) {
			data->network_joined = true;
			netjoin = true;
		}
	}

	// Attempt to recover state from EEPROM
	if (smdata_load(data)) {
		data->time_prev_pill = 0; // discard due to large t_delta
		print_sm_data(data);

		if (data->turning) {
			fprintf(stdout, "[INIT] Dev reset during turn!\n");

			// 1. Find start
			for (int i = 0; i < data->rev_step_total; i++ ) {
				run_stepper(-1, data);
				if (adc_read() < OPTICAL_THRESHOLD) break;
			}
			sleep_ms(100);

			// 2. Return to proper slot
			for (int i = 0; i < data->pill_slot * (data->rev_step_total / PILL_SLOTS); i++) {
				run_stepper(1, data);
			}
			sleep_ms(100);

			// 3. Apply offset
			for (int i = 0; i < STEPPER_OFFSET_STEPS; i++) {
				run_stepper(-1, data);
			}

			// 4. Finish dispensing interrupted (and detect drop)
			gpio_set_irq_enabled_with_callback(PIN_PIEZO, GPIO_IRQ_EDGE_FALL,
							   true, handler_piezo);

			// 4.1 step slot
			pill_dropped = false;
			for (int i = 0; i < data->rev_step_total / PILL_SLOTS; i++) {
				run_stepper(1, data);
			}
			data->time_prev_pill = time_us_32();

			// 4.2 Wait for drop
			sleep_us(PILL_DROP_TIMEOUT_US);
			gpio_set_irq_enabled(PIN_PIEZO, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, false);

			// 4.3 Log drop/!drop
			if (!pill_dropped) {
				return STATE_DROPF;
			} else  {
				if (data->network_joined) { 
					char msg[32];
					snprintf(msg, 32, "PILL(%lu): OK", data->pill_slot);
					lora_send_msg(msg);
				}
				fprintf(stdout, "[OPER] Pill drop detected!\n");
				pill_dropped = false;
			}

			// Refresh eeprom
			data->pill_slot += 1;
			data->turning = false;
			smdata_save(data); // Commit recalib to memory
		}

		if (data->network_joined) lora_send_msg("INIT: RESTORED STATE");
		return data->state;
	}

	if (data->network_joined) lora_send_msg("INIT: COMPLETE");
	return STATE_UNCALIB;
}

static sm_state_t state_uncalib(sm_data *data) {
// Device is uncalibrated, waiting for user input to calibrate
	blink_leds(data);

	if (sw_press(PIN_SW2)) {
		fprintf(stdout, "[UNCALIB] Moving to CALIB\n");
		if (data->network_joined) lora_send_msg("STATE: CALIBRATING");

		return STATE_CALIB;
	}
	return STATE_UNCALIB;
}

static sm_state_t state_calibf(sm_data *data) {
// Calibration failed, indicate to user
	blink_leds_err(data);

	if (sw_press(PIN_SW2)) {
		fprintf(stdout, "[CALIBF] Acknowledged, moving to UNCALIB!\n");
		if (data->network_joined) lora_send_msg("STATE: UNCALIBRATED");

		return STATE_UNCALIB;
	}
	return STATE_CALIBF;
}

static sm_state_t state_calib(sm_data *data) {
// Find HEAD, Count steps per revolution, Leave at HEAD
	bool opto_low = adc_read() < OPTICAL_THRESHOLD;
	bool head_found = false;
	uint8_t rev_count = 3;
	uint16_t total = 0;


	fprintf(stdout, "[CALIB] Attempting to reset HEAD\n");

	for (int i = 0; i < STEPPER_EXPECTED_STEPS * rev_count; i++) {
		run_stepper(1, data);
		blink_leds(data);

		if (adc_read() < OPTICAL_THRESHOLD && !opto_low) {
			head_found = true;
			break;
		}
		opto_low = adc_read() < OPTICAL_THRESHOLD;
	}
	if (!head_found) {
		fprintf(stderr, "[CALIB] Failed to find HEAD, moving to CALIBF!\n");
		return STATE_CALIBF;
	}


	fprintf(stdout, "[CALIB] Counting steps in revolution\n");
	opto_low = adc_read() < OPTICAL_THRESHOLD;
	for (int i = 0; i < rev_count; i++) {
		for (int j = 0; j < STEPPER_EXPECTED_STEPS * 2; j++) {
			run_stepper(1, data);
			blink_leds(data);
			total++;

			if (adc_read() < OPTICAL_THRESHOLD && !opto_low) {
				fprintf(stdout, "[CALIB] Calibration round %d/%u COMPLETE with %u steps\n", i+1, rev_count, j+1);
				opto_low = adc_read() < OPTICAL_THRESHOLD;
				break;
			}
			opto_low = adc_read() < OPTICAL_THRESHOLD;
		}
	}
	data->rev_step_total = total / rev_count;
	fprintf(stdout, "[CALIB] Counted %u steps for %u revolutions (%u per rev.)\n", total, rev_count, data->rev_step_total);

	fprintf(stdout, "[CALIB] Applying slot offset\n");
	for (int i = 0; i < STEPPER_OFFSET_STEPS; ++i) {
		run_stepper(1, data);
	}
	data->pill_slot = 0;

	fprintf(stdout, "[CALIB] Calibration complete, moving to READY!\n");
	if (data->network_joined) lora_send_msg("STATE: READY");

	return STATE_READY;
}

static sm_state_t state_ready(sm_data *data) {
// Calibration is complete, waiting for user input to start
	gpio_put(PIN_LED1, 1); gpio_put(PIN_LED2, 1); gpio_put(PIN_LED3, 1);

	if (sw_press(PIN_SW2)) {
		data->time_prev_pill = time_us_32();

		fprintf(stdout, "[READY] Moving to OPER!\n");
		if (data->network_joined) lora_send_msg("STATE: OPER");

		data->state = STATE_OPER;
		smdata_save(data);

		return STATE_OPER;
	}
	return STATE_READY;
}

static sm_state_t state_oper(sm_data *data) {
// Device is dispensing pills
	pill_dropped = false;
	uint32_t time_elapsed = time_us_32() - data->time_prev_pill;
	gpio_put(PIN_LED1, 0); gpio_put(PIN_LED2, 0); gpio_put(PIN_LED3, 0);
	//printf("[STATE_OPER] T_DELTA: %u (slot %u)\n", time_elapsed, data->pill_slot);

	//
	// Real-world TODO: Save every so often to preserve accurate uptime!
	// 

	if (time_elapsed >= PILL_DROP_INTERVAL_US) {
	// Dispense pill (drive 1 slot) after enough time has passed,
	// and enable piezo irq for the duration
		fprintf(stdout, "[OPER] Dispensing pill from slot (%u/%u)\n",
			data->pill_slot+1, PILL_SLOTS-1);
		fprintf(stdout, "[IRQ] PIEZO_ENABLED\n");
		gpio_set_irq_enabled_with_callback(PIN_PIEZO, GPIO_IRQ_EDGE_FALL,
						   true, handler_piezo);

		// Pre-turn save
		data->time_prev_pill = time_us_32();
		data->turning = true;
		smdata_save(data);

		// Turn the wheel
		for (uint16_t i = 0; i < (data->rev_step_total / PILL_SLOTS); i++) {
			run_stepper(1, data);
		}

		// Post-turn save
		data->pill_slot++;
		data->turning = false;
		smdata_save(data);


		// Pill drop window and verification
		// old: while (!pill_dropped && time_us_32() - data->time_prev_pill < PILL_DROP_TIMEOUT_US);
		sleep_us(PILL_DROP_TIMEOUT_US);
		gpio_set_irq_enabled(PIN_PIEZO, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, false);
		fprintf(stdout, "[IRQ] PIEZO_DISABLED\n]");

		if (!pill_dropped) return STATE_DROPF;

	}

	if (pill_dropped) {
		char msg[32];
		snprintf(msg, 32, "PILL(%lu): OK", data->pill_slot);
		if (data->network_joined) lora_send_msg(msg);
		fprintf(stdout, "[OPER] Pill drop detected!\n");
	}

	if (data->pill_slot >= PILL_SLOTS-1) {
	// Dispensed all pills, return to UNCALIB

		eeprom_write(SM_ADDR,0x00,1); // Nuke the Magic byte

		if (data->network_joined) lora_send_msg("STATE: COMPLETE, RESETTING");
		fprintf(stdout, "[OPER] All slots used, moving to UNCALIB\n");

		return STATE_UNCALIB;
	}
	
	// Busy-wait
	sleep_ms(100);

	return STATE_OPER;
}

static sm_state_t state_dropf(sm_data *data) {
// Device didn't detect a pill drop, indicate fail by blinking 5 times
	uint8_t blink_count_target = 5;
	uint8_t blink_count = 0;

	char msg[32];
	snprintf(msg, 32, "PILL(%lu): FAIL", data->pill_slot);
	if (data->network_joined) lora_send_msg(msg);
	fprintf(stderr, "[DROPF] Pill drop not detected!\n");

	while (blink_count != blink_count_target * 2) {
		if (blink_leds_err(data)) blink_count++;
	}
	return STATE_OPER;
}

