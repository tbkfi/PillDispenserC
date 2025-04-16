#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"

#include "statemachine.h"


static void init_pwm (uint pin, pwm_config *config, const uint duty) {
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
	adc_select_input(PIN_OPTOFORK);
}

static void set_duty (uint pin, uint duty) {
	// Applies new duty
	pwm_set_chan_level(PWM_GPIO_SLICE_NUM(pin), pwm_gpio_to_channel(pin), duty);
}

void run_stepper(const int delta, smData data) {
// Advance stepper by a logical step relative to current index.
// Does NOT keep track of slot pos.
	const uint table_step_halfs[8][4] = {
	// Half-steps table for driving stepper motor
		{1, 0, 0, 0},
		{1, 1, 0, 0},
		{0, 1, 0, 0},
		{0, 1, 1, 0},
		{0, 0, 1, 0},
		{0, 0, 1, 1},
		{0, 0, 0, 1},
		{1, 0, 0, 1} 
	};
	data.gear = (data.gear + delta + MOTOR_PHASES) % MOTOR_PHASES;

	gpio_put(PIN_STEPPER1, table_step_halfs[data.gear][0]);
	gpio_put(PIN_STEPPER2, table_step_halfs[data.gear][1]);
	gpio_put(PIN_STEPPER3, table_step_halfs[data.gear][2]);
	gpio_put(PIN_STEPPER4, table_step_halfs[data.gear][3]);
	sleep_us(STEPPER_COIL_US);

	// Shut off coils before exit
	gpio_put(PIN_STEPPER1, 0);
	gpio_put(PIN_STEPPER2, 0);
	gpio_put(PIN_STEPPER3, 0);
	gpio_put(PIN_STEPPER4, 0);
}

bool stInit(void) {
// Initialise everything needed
	stdio_init_all();
	fprintf(stdout, "\n<BOOT>\n");

	// LED (with PWM)
	pwm_config pwmc = pwm_get_default_config();
	pwm_config_set_clkdiv_int(&pwmc, CLK_DIV);
	pwm_config_set_wrap(&pwmc, CLK_WRAP);
	init_pwm(PIN_LED1, &pwmc, 500);
	init_pwm(PIN_LED2, &pwmc, 500);
	init_pwm(PIN_LED3, &pwmc, 500);

	// SW
	gpio_init(PIN_SW2);
	gpio_set_dir(PIN_SW2, GPIO_IN);
	gpio_pull_up(PIN_SW2);

	// Stepper & Optofork
	init_stepper();
	init_optofork();

	return true;
}

bool stUncalib(void) {
// Device is uncalibrated, waiting for user input to calibrate
	set_duty(PIN_LED1, CLK_WRAP+1);
	set_duty(PIN_LED2, CLK_WRAP+1);
	set_duty(PIN_LED3, CLK_WRAP+1);

	if (!gpio_get(PIN_SW2)) {
		while (!gpio_get(PIN_SW2));
		sleep_ms(50);
		return true; // Continue to CALIB
	}
	
	return false;
}

bool stCalib(void) {
// Find Head, Calibrate Steps, Return to Head.
	uint head_found = 0;
	uint calib_revolutions = 3;
	uint total = 0;

	for (int i = 0; i < MOTOR_RESOLUTION * 4; i++) {
	// Find head (4 revs. max tries)
		cmd_run(1);
		//printf("%d/%d\n",i,MOTOR_RESOLUTION/MOTOR_SLOTS/2);
		if (adc_read() < OPTICAL_THRESHOLD && i > MOTOR_RESOLUTION/MOTOR_SLOTS/2) {
		// if i> qurantees a whole revolution!
			head_found = 1;
			printf("\n[CALIB] Finding Head SUCCESSFUL\n");
			break;
		}
	}
	if (!head_found) {
		printf("\n[CALIB] Finding Head FAILED\n");
		motor_coil_off();
		return;
	}

	printf("[CALIB] Counting steps...\n");
	for (int i = 0; i < calib_revolutions; i++) {
	// Calibrate logical steps in a revolution
		for (int j = 0; j < MOTOR_RESOLUTION * 2; j++) {
			cmd_run(1);
			total++;
			if (adc_read() < OPTICAL_THRESHOLD && j > MOTOR_RESOLUTION*2 / MOTOR_SLOTS) {
				printf("[CALIB] Calibration round %d/%u COMPLETE with %u steps\n", i+1, calib_revolutions, j+1);
				break;
			}
		}
	}

	for (int i = 0; i < (MOTOR_RESOLUTION / MOTOR_SLOTS) / MOTOR_OFFSET; ++i) {
	// Offset for physical mismatch
		cmd_run(1);
	}
	printf("[CALIB] Offset applied\n");

	stepper_status.calibration = true;
	stepper_status.steps = total / calib_revolutions;
	stepper_status.pos = 0;
	printf("[CALIB] Counted %u steps for %u revolutions (%u per rev.)\n", total, calib_revolutions, stepper_status.steps);
}
	return false;
}

bool stReady(smData *data) {
// Calibration is complete, waiting for user input to start
	set_duty(PIN_LED1, CLK_WRAP+1)
	set_duty(PIN_LED2, CLK_WRAP+1)
	set_duty(PIN_LED3, CLK_WRAP+1)

	if (!gpio_get(PIN_SW2)) {
		while(!gpio_get(PIN_SW2));
		sleep_ms(50);
		data->time_prev_pill = time_us_32();
		return true;
	}
	return false;
}

void stOper(smData *data) {
// Device is dispensing pills
	uint32_t time_now = time_us_32();
	uint32_t time_prev = data->time_prev_pill;
	
	set_duty(PIN_LED1, CLK_WRAP+1)
	set_duty(PIN_LED2, CLK_WRAP+1)
	set_duty(PIN_LED3, CLK_WRAP+1)

	// Dispense pill (drive 1 slot)
	if (time_now - time_prev >= PILL_INTERVAL ) {
		for (int i = 0; i < (data->total_steps / PILL_SLOTS); i++) {
			run_stepper(1);
		}
		data->pill_position = (data->pill_position + 1 + PILL_SLOTS) % PILL_SLOTS;
	}
}
















