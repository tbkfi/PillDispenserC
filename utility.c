// PILLDISPENSERC
// utility.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"

#include "utility.h"
#include "driver/iuart.h"


void init_sw(void) {
// Convenience for initialising SW buttons
	gpio_init(PIN_SW1); gpio_set_dir(PIN_SW1, GPIO_IN); gpio_pull_up(PIN_SW1);
	gpio_init(PIN_SW2); gpio_set_dir(PIN_SW2, GPIO_IN); gpio_pull_up(PIN_SW2);
	gpio_init(PIN_SW3); gpio_set_dir(PIN_SW3, GPIO_IN); gpio_pull_up(PIN_SW3);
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
// e.g.: gpio_set_irq_enabled_with_callback(PIN_PIEZO, GPIO_IRQ_EDGE_FALL, true, callback);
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

void print_sm_data(sm_data *data) {
// Print statemachine data to stdout
    printf(
        "\n[SM_INFO]\n"
        "Magic byte       : 0x%02X\n"
        "State            : %d\n"
        "Uptime           : %lu\n"
        "Stepper Index    : %u\n"
        "Steps in Rev     : %u\n"
        "Step Position    : %u\n"
        "Pill Slot        : %u\n"
        "Last Pill Time   : %lu\n"
        "Last LED Trigger : %lu\n"
        "Network Joined   : %s\n",
        data->magic,
        data->state,
        (unsigned long)data->time_current,
        data->stepper_index,
        data->rev_step_total,
        data->rev_step_current,
        data->pill_slot,
        (unsigned long)data->time_prev_pill,
        (unsigned long)data->led_last_trigger,
        data->network_joined ? "Yes" : "No"
    );
    putchar('\n');
}


bool lora_read_timeout(uint8_t *buffer, size_t buffer_size) {
// Retrieve received data from LoRa to buffer, has timeout
	uint32_t time_start = time_us_32();
	uint16_t len = 0;
	uint16_t len_total = 0;

	while (time_us_32() - time_start < LORA_TIMEOUT_US) {
	// Wait for response from LoRa
		len = iuart_read(IUART_NUM, buffer + len_total, buffer_size - len_total - 1);
		if (len > 0) {
		// If received data
			for (uint16_t i = len_total; i < len_total+len; i++) {
			// Observe new segment for termination sequence ("\r\n")
				if (buffer[i] == '\n' && buffer[i-1] == '\r') {
					buffer[i-1] = '\0';

					// Debug print
					//printf("[LORA_READ] Response (full): \"%s\"\n", buffer);
					return true;
				} 
			}
			len_total += len;
		}
	}
	buffer[len_total] = '\0';

	// Debug print
	//if (len_total > 0) printf("[LORA_READ] Response (partial): \"%s\"\n", buffer);

	return false;
}

bool lora_status(void) {
// Check if LoRa module is responsive (5 attempts w/ timeouts)
	uint8_t buffer[BUFFER_LEN];
	
	for (uint8_t i = 0; i < 5; i++) {
		iuart_send(IUART_NUM, "AT\r\n");
		lora_read_timeout(buffer, sizeof(buffer));

		if (strstr((char*)buffer, "OK")) {
			printf("[LORA_AT] SUCCESS!\n");
			return true;
		}
	}

	fprintf(stderr, "[LORA_AT] NO RESPONSE!\n");
	return false;
}

bool lora_send_msg(char *message) {
// Send MSG using LoRa module
	uint8_t buffer[BUFFER_LEN];
	char data[BUFFER_LEN];
	snprintf(data, sizeof(data), "AT+MSG=\"%s\"\r\n", message);
	
	if (!lora_status()) return false;
	fprintf(stdout, "[LORA_MSG] Sending message...\n");

	// Send MSG, and wait for success message
	uint32_t time_start = time_us_32();
	iuart_send(IUART_NUM, data);

	while (time_us_32() - time_start < MSG_TIMEOUT_US) {
	// Sending MSG can take a long time
		fprintf(stdout, "[LORA_MSG] Awaiting response...\n");

		if (lora_read_timeout(buffer, sizeof(buffer))) {
			// RXWIN is questionable, but still used here
			if (strstr((char*)buffer, "RXWIN") || strstr((char*)buffer, "Done")) {
				printf("[LORA_MSG] SENT!\n");
				return true;
			}
			if (strstr((char*)buffer, "Please join network")) {
				fprintf(stderr, "[LORA_MSG] Not joined to network!\n");
				return false;
			}
		}
		sleep_ms(200);
	}
	fprintf(stderr, "[LORA_MSG] NO CONFIRMATION!\n");
	return false;
}

bool lora_connect_to_network(void) {
// Connect LoRa to network
	uint8_t buffer[BUFFER_LEN];
	
	if (!lora_status()) return false;

	// NETORK MODE
	iuart_send(IUART_NUM, "AT+MODE=LWOTAA\r\n");
	lora_read_timeout(buffer, sizeof(buffer));
	if (!strstr((char*)buffer, "LWOTAA")) {
		fprintf(stderr, "[LORA_JOIN] NWMODE: FAIL\n");
		return false;
	} else { printf("[LORA_JOIN] NWMODE: OK\n"); }

	// APPKEY
	char appkey[BUFFER_LEN];
	snprintf(appkey, sizeof(appkey), "AT+KEY=APPKEY,\"%s\"\r\n", LORA_APPKEY);

	iuart_send(IUART_NUM, appkey);
	lora_read_timeout(buffer, sizeof(buffer));
	if (!strstr((char*)buffer, "APPKEY")) {
		fprintf(stderr, "[LORA_JOIN] APPKEY: FAIL\n");
		return false;
	} else { printf("[LORA_JOIN] APPKEY: OK\n"); }

	// OPMODE
	iuart_send(IUART_NUM, "AT+CLASS=A\r\n");
	lora_read_timeout(buffer, sizeof(buffer));
	if (!strstr((char*)buffer, "+CLASS: A")) {
		fprintf(stderr, "[LORA_JOIN] OPMODE: FAIL\n");
		return false;
	} else { printf("[LORA_JOIN] OPMODE: OK\n"); }

	// PORT
	iuart_send(IUART_NUM, "AT+PORT=8\r\n");
	lora_read_timeout(buffer, sizeof(buffer));
	if (!strstr((char*)buffer, "+PORT: 8")) {
		fprintf(stderr, "[LORA_JOIN] PORT: FAIL\n");
		return false;
	} else { printf("[LORA_JOIN] PORT: OK\n"); }

	// JOIN
	// 1. +JOIN: Start		process start
	// 2. +JOIN: NORMAL		join method
	// 3. +JOIN: Network joined	join process complete
	// 4. +JOIN: NetID [...]	info on netid and dev_addr
	// 5. +JOIN: Done		process complete
	uint32_t time_start = time_us_32();
	bool joined = false;
	iuart_send(IUART_NUM, "AT+JOIN\r\n");
	while (!joined && time_us_32() - time_start < NETJOIN_TIMEOUT_US) {
		if (lora_read_timeout(buffer, sizeof(buffer))) {
			if (strstr((char*)buffer, "Network joined")) {
				joined = true;
			}
			if (strstr((char*)buffer, "Join failed")) {
				fprintf(stderr, "[LORA_JOIN] Failed to join!\n");
				return false;
			}
		}
		printf("[LORA_JOIN] Waiting for join to complete...\n");
		sleep_ms(200);
	}

	if (!joined) {
		fprintf(stderr, "[LORA_JOIN] Failed to join!\n");
		return false;
	}
	
	// Send a short notice that device joined
	char message[] = "Device has joined the network!";
	lora_send_msg(message);
	return true;
}


uint16_t crc16(const uint8_t *pData, size_t len) {
// Calculate and return CRC16 for buffer contents, from lab5 instructions
	uint8_t x;
	uint16_t crc = 0xFFFF;
	while (len--) {
		x = crc >> 8 ^ *pData++;
		x ^= x >> 4;
		crc = (crc << 8) ^ ((uint16_t) (x << 12)) ^ ((uint16_t) (x << 5)) ^ ((uint16_t) x);
	}
	return crc;
}

void print_raw_buffer(uint8_t *buffer, size_t len) {
// Debugging print as HEX grouped by bytes, courtesy of ChatGPT
	printf("==== Raw BUFFER Dump (%zu bytes) ====\n", len);
	for (size_t i = 0; i < len; ++i) {
		if (i % 8 == 0) printf("0x%04zx: ", i);
		printf("%02X ", buffer[i]);
		if (i % 8 == 7 || i == len - 1) putchar('\n');
	}
	printf("=====================================\n");
}

