// PILLDISPENSERC
// i2c.h
#include <stdbool.h>
#include <stdint.h>

/* The idea is to have functions for the following purposes
 *  1: Initialise I2C for use
 *  2: Write ALL SM data into EEPROM (apply 32bit start value & CRC)
 *  3: Read ALL SM data from EEPROM (verify 32bit start value & CRC)
 *  4: Verify 32bit start value is present
*/

#define PORT i2c1
#define SDA_PIN 14
#define SCL_PIN 15
#define BAUDRATE_HZ (100 * 1000)

#define ADDRESS		0x50
#define ADDRESS_START	0x0000
#define ADDRESS_END	(0x4000-1)
#define ADDRESS_TOTAL	0x8000		// Total addresses

#define WRITE_DELAY_MS	5
#define PAGES		512		// Total page count
#define PAGE_SIZE	64		// Total page size
#define PAGE_MEM_SIZE	8		// Page members are 8bits

#define SMDATA_CHECK	0xFF005599


void init_i2c(void);
uint8_t split32_to8(uint32_t *src, size_t count, uint8_t *dst);

bool eeprom_read(uint16_t address, uint8_t *buffer);
bool eeprom_write(uint16_t address, uint8_t *buffer);

