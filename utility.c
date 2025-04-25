// PILLDISPENSERC
// utility.c
#include <stdio.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"

#include "utility.h"


void init_sw(void) {
// Convenience for initialising SW buttons
	gpio_init(PIN_SW1);	gpio_set_dir(PIN_SW1, GPIO_IN); gpio_pull_up(PIN_SW1);
	gpio_init(PIN_SW2);	gpio_set_dir(PIN_SW2, GPIO_IN); gpio_pull_up(PIN_SW2);
	gpio_init(PIN_SW3);	gpio_set_dir(PIN_SW3, GPIO_IN); gpio_pull_up(PIN_SW3);
}

void init_led(void) {
// Convenience for initialising LEDs without PWM
	gpio_init(PIN_LED1); gpio_set_dir(PIN_LED1, GPIO_OUT); gpio_put(PIN_LED1, 0);
	gpio_init(PIN_LED2); gpio_set_dir(PIN_LED2, GPIO_OUT); gpio_put(PIN_LED2, 0);
	gpio_init(PIN_LED3); gpio_set_dir(PIN_LED3, GPIO_OUT); gpio_put(PIN_LED3, 0);
}

void init_stepper(void) {
// Convenience for initialising Stepper Motor
	gpio_init(PIN_STEPPER1); gpio_set_dir(PIN_STEPPER1, GPIO_OUT); gpio_put(PIN_STEPPER1, 0);
	gpio_init(PIN_STEPPER2); gpio_set_dir(PIN_STEPPER2, GPIO_OUT); gpio_put(PIN_STEPPER2, 0);
	gpio_init(PIN_STEPPER3); gpio_set_dir(PIN_STEPPER3, GPIO_OUT); gpio_put(PIN_STEPPER3, 0);
	gpio_init(PIN_STEPPER4); gpio_set_dir(PIN_STEPPER4, GPIO_OUT); gpio_put(PIN_STEPPER4, 0);
} 

void init_optofork(void) {
// Convenience for initialising Optical Fork
	adc_init();
	adc_gpio_init(PIN_OPTOFORK);
	gpio_pull_up(PIN_OPTOFORK);
	adc_select_input(OPTICAL_ADC);
}

void init_piezo(void) {
// Convenience for initialising Piezo sensor with IRQ
// IRQ should not always be on to avoid false positives during use!
// e.g.: < gpio_set_irq_enabled_with_callback(PIN_PIEZO, GPIO_IRQ_EDGE_FALL, true, callback); >
	gpio_init(PIN_PIEZO);
	gpio_pull_up(PIN_PIEZO);
	gpio_set_dir(PIN_PIEZO, GPIO_IN);
}


bool sw_press(uint pin) {
// Convenience function that bundles sw press detection and debounce
	if (!gpio_get(pin)) {
		while (!gpio_get(pin));
		fprintf(stdout, "\n[INPUT] SW_PRESS (%u)\n", pin);
		sleep_ms(SW_DEBOUNCE_MS);
		return true;
	}
	return false;
}

bool blink_leds(sm_data *data) {
// Toggle leds on/off depending on their current state and last toggle time
	if (time_us_32() - data->led_last_trigger > LED_BLINK_SPEED_US) {
		data->led_last_trigger = time_us_32();
		bool led_next_state = !gpio_get(PIN_LED1);
		gpio_put(PIN_LED1, led_next_state);
		gpio_put(PIN_LED2, led_next_state);
		gpio_put(PIN_LED3, led_next_state);
		return true;
	}
	return false;
}

bool blink_leds_err(sm_data *data) {
// Toggle leds on/off depending on their current state and last toggle time
	if (time_us_32() - data->led_last_trigger > LED_BLINK_SPEED_US / 2) {
		data->led_last_trigger = time_us_32();
		bool led_next_state = !gpio_get(PIN_LED1);
		gpio_put(PIN_LED1, led_next_state);
		gpio_put(PIN_LED2, led_next_state);
		gpio_put(PIN_LED3, led_next_state);
		return true;
	}
	return false;
}

void run_stepper(int delta, sm_data *data) {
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
	gpio_put(PIN_STEPPER1, 0); gpio_put(PIN_STEPPER2, 0);
	gpio_put(PIN_STEPPER3, 0); gpio_put(PIN_STEPPER4, 0);
}

