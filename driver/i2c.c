#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "../statemachine.h"
#include "../utility.h"
#include "i2c.h"


void init_i2c(void) {
// Initialise I2C
	i2c_init(PORT, BAUDRATE_HZ);
	gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
	gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
	gpio_pull_up(SDA_PIN);
	gpio_pull_up(SCL_PIN);
}

int split_u32_to_8(uint32_t src, uint8_t *dst, int pos) {
// Split uint32_t to bytes, and insert to dst at pos
	dst[pos++] = (src >> 24) & 0xFF;
	dst[pos++] = (src >> 16) & 0xFF;
	dst[pos++] = (src >> 8 ) & 0xFF;
	dst[pos++] = src & 0xFF;
	return pos;
}

int split_u16_to_8(uint16_t src, uint8_t *dst, int pos) {
// Split uint16_t to bytes, and insert to dst at pos
	dst[pos++] = (src >> 8) & 0xFF;
	dst[pos++] = src & 0xFF;
	return pos;
}

uint32_t merge_u32_from_8(uint8_t *src, int *pos) {
// Merge four 8bit into uint32_t, while updating pos
    uint32_t dst = 0;

    dst |= ( (uint32_t) src[*pos]   << 24);
    dst |= ( (uint32_t) src[*pos+1] << 16);
    dst |= ( (uint32_t) src[*pos+2] << 8);
    dst |= ( (uint32_t) src[*pos+3] << 0);
    *pos += 4;

    return dst;
}

uint16_t merge_u16_from_8(uint8_t *src, int *pos) {
// Merge two 8bit into uint16_t, while updating pos
    uint16_t dst = 0;

    dst |= ( (uint16_t) src[*pos]   << 8);
    dst |= ( (uint16_t) src[*pos+1] << 0);
    *pos += 2;

    return dst;
}

bool eeprom_read(uint16_t address, uint8_t *buffer, int count) {
// Read 'n' bytes to buffer from EEPROM
	uint8_t mem_address[2];
	int response = 0;

	mem_address[0] = (address >> 8) & 0xFF;
	mem_address[1] = address & 0xFF;

	response = i2c_write_blocking(PORT, ADDRESS, mem_address, 2, true);
	if (response == 2) {
		response = i2c_read_blocking(PORT, ADDRESS, buffer, count, false);
		if (response == count) return true;
	}

	fprintf(stderr, "[EEPROM_READ] Read fail (%d)!\n", response);
	return false;
}

bool eeprom_write(uint16_t address, uint8_t *buffer, int count) {
// Write 'n' bytes from buffer to EEPROM
	uint8_t data[2+count];
	int response = 0;

	data[0] = (address >> 8) & 0xFF;
	data[1] = address & 0xFF;
	memcpy(&data[2], buffer, count);

	response = i2c_write_blocking(PORT, ADDRESS, data, 2+count, false);
	sleep_ms(WRITE_DELAY_MS);

	if (response == 2+count) return true;
	
	printf("[EEPROM_WRITE] Write fail (%d)!\n", response);
	return false;
}

bool smdata_save(sm_data *data) {
// Save SMDATA to EEPROM (stay within PAGE_SIZE!)
	uint8_t buffer[PAGE_SIZE];
	int pos = 0;
	bool status = false;
	uint16_t crc = 0;
	
	// 8bit data members
	buffer[pos++] = data->magic;
	buffer[pos++] = data->state;
	buffer[pos++] = data->stepper_index;
	buffer[pos++] = data->pill_slot;
	//buffer[pos++] = data->network_joined;
	buffer[pos++] = data->turning;

	// 16bit data members
	pos = split_u16_to_8(data->rev_step_total, buffer, pos);
	pos = split_u16_to_8(data->rev_step_current, buffer, pos);
	
	// 32bit data members
	pos = split_u32_to_8(data->time_current, buffer, pos);
	pos = split_u32_to_8(data->time_prev_pill, buffer, pos);
	pos = split_u32_to_8(data->led_last_trigger, buffer, pos);

	// Append CRC16
	crc = crc16(buffer, pos);
	pos = split_u16_to_8(crc, buffer, pos);

	status = eeprom_write(SM_ADDR, buffer, pos);

	// Debug print
	//fprintf(stdout, "\n[SM_SAVE] DEBUG PRINTS\n");
	//print_sm_data(data);
	//print_raw_buffer(buffer, pos);
	//putchar('\n');

	if (!status) fprintf(stderr, "[SM_SAVE] Failed saving data!\n");
	else fprintf(stdout, "[SM_SAVE] Saved data!\n");

	return status;
}

bool smdata_load(sm_data *data) {
// Load SMDATA from EEPROM
	uint8_t buffer[SM_DLEN];
	int len = sizeof(buffer);
	int pos = 0;
	bool status = false;

	// Load data
	status = eeprom_read(SM_ADDR, buffer, sizeof(buffer));
	if (!status) {
		fprintf(stderr, "[SM_LOAD] Reading failed!\n");
		return false;
	}
	
	// Verify: Magic
	if (buffer[pos] != SM_MAGIC) {
		fprintf(stderr, "[SM_LOAD] Magic failed!\n");
		return false;
	}

	// Verify: CRC
	if (crc16(buffer, len) != 0) {
		fprintf(stderr, "[SM_LOAD] CRC failed!\n");
		return false;
	}

	// Recover previous state
	// MIND THE ORDER (must match the smdata_save() !)
	print_raw_buffer(buffer, SM_DLEN);
	
	// 8bit data members
	data->magic		= (uint8_t)	buffer[pos++];
	data->state		= (sm_state_t)	buffer[pos++];
	data->stepper_index	= (uint8_t)	buffer[pos++];
	data->pill_slot		= (uint8_t)	buffer[pos++];
	//data->network_joined	= (bool)	buffer[pos++];
	data->turning		= (bool)	buffer[pos++];

	// 16bit data members
	data->rev_step_total = merge_u16_from_8(buffer, &pos);
	data->rev_step_current = merge_u16_from_8(buffer, &pos);

	// 32bit data members
	data->time_current = merge_u32_from_8(buffer, &pos);
	data->time_prev_pill = merge_u32_from_8(buffer, &pos);
	data->led_last_trigger = merge_u32_from_8(buffer, &pos);


	// Failsafe
	if (data->pill_slot > PILL_SLOTS-1) data->state = STATE_UNCALIB;

	fprintf(stdout, "[SM_LOAD] Restored state from EEPROM\n");
	return true;
}

