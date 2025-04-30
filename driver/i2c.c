#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "i2c.h"


void init_i2c(void) {
// Initialise I2C
	i2c_init(PORT, BAUDRATE_HZ);
	gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
	gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
	gpio_pull_up(SDA_PIN);
	gpio_pull_up(SCL_PIN);
}

uint8_t split32_to8(uint32_t *src, size_t count, uint8_t *dst) {
// Create a uint8_t buffer from uint32_t src
	uint16_t i = 0;
	for (uint16_t j = 0; j < count; j++) {
		for (int k = 24; k >= 0; k -= 8) {
		// Assign highest byte through smallest byte to dst
			dst[i++] = (src[j] >> k) & 0xFF;
		}
	}
	return i;
}

bool eeprom_read(uint16_t address, uint8_t *data) {
// Write 'buffer' content to address location on EEPROM

	// Create 16bit memory address
	uint8_t mem_address[2];
	mem_address[0] = (address >> 8) & 0xFF;
	mem_address[1] = address & 0xFF;

	// Set active address, and read
	i2c_write_blocking(PORT, ADDRESS, mem_address, 2, true);
	int response = i2c_read_blocking(PORT, ADDRESS, data, 1, false);

	if (response < 0) {
		fprintf(stderr, "FAILED TO SET ADDR\n");
		return false;
	}

	//printf("[EEPROM_READ] Response: %d\n", response);
	if (response < 0) return false;
	
	return true;
}

bool eeprom_write(uint16_t address, uint8_t *data) {
// Write 'buffer' contents to 'page_nr'
	uint8_t buffer[3];
	buffer[0] = (address >> 8) & 0xFF;
	buffer[1] = address & 0xFF;
	buffer[2] = *data;

	// Set active address
	int response = i2c_write_blocking(PORT, ADDRESS, buffer, 3, false);

	if (response < 0) return false;

	//printf("[EEPROM_WRITE] Response: %d\n", response);
	
	return true;
}

