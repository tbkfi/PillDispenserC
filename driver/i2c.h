// PILLDISPENSERC
// i2c.h
#include <stdbool.h>
#include <stdint.h>
#include "../statemachine.h"

#define PORT i2c1
#define SDA_PIN 14
#define SCL_PIN 15
#define BAUDRATE_HZ (100 * 1000)

#define ADDRESS		0x50	// EEPROM dev address
#define ADDRESS_TOTAL	0x8000	// Total memory addresses

#define WRITE_DELAY_MS	5	// EEPROM write delay
#define PAGES		512	// EEPROM page count
#define PAGE_SIZE	64	// EEPROM page size
#define PAGE_MEM_SIZE	8	// EEPROM page member size


void init_i2c(void);

int split_u32_to_8(uint32_t src, uint8_t *dst, int pos);
int split_u16_to_8(uint16_t src, uint8_t *dst, int pos);
uint32_t merge_u32_from_8(uint8_t *src, int *pos);
uint16_t merge_u16_from_8(uint8_t *src, int *pos);

bool eeprom_read(uint16_t address, uint8_t *buffer, int count);
bool eeprom_write(uint16_t address, uint8_t *buffer, int count);
bool smdata_load(sm_data *data);
bool smdata_save(sm_data *data);

