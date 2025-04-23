// PillDispenserC
// statemachine.c
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"

#include "statemachine.h"

static bool pill_dropped = false;


void init_statemachine(sm_data *data) {
// Set default values for statemachine
	data->state = STATE_INIT;
	data->stepper_index = 0;
	data->rev_step_total = 0;
	data->rev_step_current = 0;
	data->pill_slot = 0;
	data->time_prev_pill = 0;
	data->led_last_trigger = 0;
}

void run_statemachine(sm_data *data) {
// Run the statemachine
	switch (data->state) {
		case STATE_INIT:
			data->state = state_init();
			break;
		case STATE_UNCALIB:
			data->state = state_uncalib();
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


static void init_led(void) {
// Convenience for initialising LEDs without PWM
	gpio_init(PIN_LED1);
	gpio_init(PIN_LED2);
	gpio_init(PIN_LED3);

	gpio_set_dir(PIN_LED1, GPIO_OUT);
	gpio_set_dir(PIN_LED2, GPIO_OUT);
	gpio_set_dir(PIN_LED3, GPIO_OUT);

	gpio_put(PIN_LED1, 0);
	gpio_put(PIN_LED2, 0);
	gpio_put(PIN_LED3, 0);
}

static void init_pwm(uint pin, pwm_config *config, uint duty) {
// Convenience for initialising LEDs with PWM
	const uint slice = PWM_GPIO_SLICE_NUM(pin);
	const uint chann = pwm_gpio_to_channel(pin);

	pwm_init(slice, config, true);
	gpio_set_function(pin, GPIO_FUNC_PWM);
	pwm_set_chan_level(slice, chann, duty);
	pwm_set_enabled(slice, true);
}

static void init_stepper(void) {
// Convenience for initialising Stepper Motor
	gpio_init(PIN_STEPPER1);
	gpio_set_dir(PIN_STEPPER1, GPIO_OUT);
	gpio_put(PIN_STEPPER1, 0);

	gpio_init(PIN_STEPPER2);
	gpio_set_dir(PIN_STEPPER2, GPIO_OUT);
	gpio_put(PIN_STEPPER2, 0);
	
	gpio_init(PIN_STEPPER3);
	gpio_set_dir(PIN_STEPPER3, GPIO_OUT);
	gpio_put(PIN_STEPPER3, 0);

	gpio_init(PIN_STEPPER4);
	gpio_set_dir(PIN_STEPPER4, GPIO_OUT);
	gpio_put(PIN_STEPPER4, 0);
} 

static void init_optofork(void) {
// Convenience for initialising Optical Fork
	adc_init();
	adc_gpio_init(PIN_OPTOFORK);
	gpio_pull_up(PIN_OPTOFORK);
	adc_select_input(OPTICAL_ADC);
}

static void handler_piezo(uint gpio, uint32_t event_mask) {
// Handle detection from piezo signal (file static var.)
	pill_dropped = true;
}

static void init_piezo(gpio_irq_callback_t callback) {
// Convenience for initialising Piezo sensor with IRQ
// IRQ should not be always on: gpio_set_irq_enabled_with_callback(PIN_PIEZO, GPIO_IRQ_EDGE_FALL, true, callback);
	gpio_init(PIN_PIEZO);
	gpio_pull_up(PIN_PIEZO);
	gpio_set_dir(PIN_PIEZO, GPIO_IN);
}


static void set_duty(uint pin, uint duty) {
// Convenience for updating PWM pin duty cycle
	pwm_set_chan_level(PWM_GPIO_SLICE_NUM(pin), pwm_gpio_to_channel(pin), duty);
}

static bool blink_leds(sm_data *data) {
// Toggle leds on/off depending on current state and last toggle time
	if (time_us_32() - data->led_last_trigger > LED_BLINK_SPEED_US) {
		bool led_state = !gpio_get(PIN_LED1);
		gpio_put(PIN_LED1, led_state);
		gpio_put(PIN_LED2, led_state);
		gpio_put(PIN_LED3, led_state);
		data->led_last_trigger = time_us_32();
		return true;
	}
	return false;
}

static void run_stepper(int delta, sm_data *data) {
// Step the stepper motor (relative to current stepper_index) by delta
	int8_t incr = 0;
	if (delta > 0) { incr = 1; } else { incr = -1; }

	const uint8_t table[8][4] = {
		{1, 0, 0, 0},
		{1, 1, 0, 0},
		{0, 1, 0, 0},
		{0, 1, 1, 0},
		{0, 0, 1, 0},
		{0, 0, 1, 1},
		{0, 0, 0, 1},
		{1, 0, 0, 1} 
	};

	for (int i = 0; i < abs(delta); i++) {
	// Increment stepper_index and move head, for 'delta' times
		data->stepper_index = (data->stepper_index + incr + STEPPER_INDEX_COUNT) % STEPPER_INDEX_COUNT;
		data->rev_step_current = (data->rev_step_total + incr + data->rev_step_total) % data->rev_step_total;
		gpio_put(PIN_STEPPER1, table[data->stepper_index][0]);
		gpio_put(PIN_STEPPER2, table[data->stepper_index][1]);
		gpio_put(PIN_STEPPER3, table[data->stepper_index][2]);
		gpio_put(PIN_STEPPER4, table[data->stepper_index][3]);
		sleep_us(STEPPER_COIL_US);	// Coil on duration per step
	}

	// Shut coils off before exit
	gpio_put(PIN_STEPPER1, 0);
	gpio_put(PIN_STEPPER2, 0);
	gpio_put(PIN_STEPPER3, 0);
	gpio_put(PIN_STEPPER4, 0);
}

static sm_state_t state_init(void) {
// Initialise device and components
	stdio_init_all();
	fprintf(stdout, "\n<BOOT (PILLDISPENSER)>\n");

	// LED 
	pwm_config pwmc = pwm_get_default_config();
	pwm_config_set_clkdiv_int(&pwmc, CLK_DIV);
	pwm_config_set_wrap(&pwmc, CLK_WRAP);
	init_led();
	//init_pwm(PIN_LED1, &pwmc, 500);
	//init_pwm(PIN_LED2, &pwmc, 500);
	//init_pwm(PIN_LED3, &pwmc, 500);

	// SW
	gpio_init(PIN_SW2);
	gpio_set_dir(PIN_SW2, GPIO_IN);
	gpio_pull_up(PIN_SW2);

	// Stepper & Optofork & Piezo
	init_stepper();
	init_piezo(handler_piezo);
	init_optofork();

	return STATE_UNCALIB;
}

static sm_state_t state_uncalib(void) {
// Device is uncalibrated, waiting for user input to calibrate
	//set_duty(PIN_LED1, (CLK_WRAP+1)/2);
	//set_duty(PIN_LED2, (CLK_WRAP+1)/2);
	//set_duty(PIN_LED3, (CLK_WRAP+1)/2);
	gpio_put(PIN_LED1, 1);
	gpio_put(PIN_LED2, 1);
	gpio_put(PIN_LED3, 1);

	if (!gpio_get(PIN_SW2)) {
		while (!gpio_get(PIN_SW2));
		sleep_ms(50);
		return STATE_CALIB;
	}
	
	return STATE_UNCALIB;
}

static sm_state_t state_calibf(sm_data *data) {
// Calibration failed, indicate to user
	blink_leds(data);

	fprintf(stderr, "[CALIB] FAILED\n");
	if (!gpio_get(PIN_SW2)) {
		while (!gpio_get(PIN_SW2));
		sleep_ms(50);
		return STATE_UNCALIB;
	}
	return STATE_CALIBF;
}

static sm_state_t state_calib(sm_data *data) {
// Find HEAD, Count steps per revolution, Leave at HEAD
	bool head_found = false;
	uint8_t rev_count = 3;
	uint16_t total = 0;

	fprintf(stdout, "[CALIB] Attempting to reset HEAD\n");
	for (int i = 0; i < STEPPER_EXPECTED_STEPS * rev_count; i++) {
		run_stepper(1, data);
		blink_leds(data);
		if (adc_read() < OPTICAL_THRESHOLD && i > STEPPER_EXPECTED_STEPS / PILL_SLOTS / 2) {
			head_found = true;
			break;
		}
	}
	if (!head_found) return STATE_CALIBF;

	fprintf(stdout, "[CALIB] Counting steps in revolution\n");
	for (int i = 0; i < rev_count; i++) {
		for (int j = 0; j < STEPPER_EXPECTED_STEPS * 2; j++) {
			run_stepper(1, data);
			blink_leds(data);
			total++;
			if (adc_read() < OPTICAL_THRESHOLD && j > STEPPER_EXPECTED_STEPS / PILL_SLOTS) {
				fprintf(stdout, "[CALIB] Calibration round %d/%u COMPLETE with %u steps\n", i+1, rev_count, j+1);
				break;
			}
		}
	}
	data->rev_step_total = total / rev_count;
	fprintf(stdout, "[CALIB] Counted %u steps for %u revolutions (%u per rev.)\n", total, rev_count, data->rev_step_total);

	fprintf(stdout, "[CALIB] Applying slot offset\n");
	for (int i = 0; i < STEPPER_OFFSET_STEPS; ++i) {
		run_stepper(1, data);
	}
	data->pill_slot = 0;

	return STATE_READY;
}

static sm_state_t state_ready(sm_data *data) {
// Calibration is complete, waiting for user input to start
	gpio_put(PIN_LED1, 1);
	gpio_put(PIN_LED2, 1);
	gpio_put(PIN_LED3, 1);

	if (!gpio_get(PIN_SW2)) {
		while(!gpio_get(PIN_SW2));
		sleep_ms(50);
		data->time_prev_pill = time_us_32();
		return STATE_OPER;
	}
	return STATE_READY;
}

static sm_state_t state_oper(sm_data *data) {
// Device is dispensing pills
	data->pill_dropped = false;
	uint32_t time_delta = time_us_32() - data->time_prev_pill;

	gpio_put(PIN_LED1, 1);
	gpio_put(PIN_LED2, 1);
	gpio_put(PIN_LED3, 1);

	printf("T_DELTA: %u (slot %u)\n", time_delta, data->pill_slot);
	if (time_delta >= PILL_INTERVAL) {
	// Dispense pill (drive 1 slot) after enough time has passed, enable piezo irq
		gpio_set_irq_enabled_with_callback(PIN_PIEZO, GPIO_IRQ_EDGE_FALL, true, handler_piezo);
		for (int i = 0; i < (data->rev_step_total / PILL_SLOTS); i++) {
			run_stepper(1, data);
		}
		data->time_prev_pill = time_us_32();
		data->pill_slot++;

		// Wait until pill is verified to be dropped, or past timeout period: t=sqrt(2x/a)= ~0.1s
		while (!pill_dropped && time_us_32() - data->time_prev_pill < PILL_DROP_T_US);
		gpio_set_irq_enabled(PIN_PIEZO, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, false);
		if (!pill_dropped) return STATE_DROPF; // If no pill, indicate failure
		pill_dropped = false; // Reset drop-value for next round
	}

	// If gone through all pill slots, reset to start
	if (data->pill_slot >= PILL_SLOTS-1) return STATE_UNCALIB;

	return STATE_OPER;
}

static sm_state_t state_dropf(sm_data *data) {
// Device didn't detect a pill drop, indicate fail by blinking 5 times
	uint8_t blink_count_target = 5;
	uint8_t blink_count = 0;

	while (blink_count != blink_count_target * 2) {
		if (blink_leds(data)) blink_count++;
	}
	return STATE_OPER;
}

