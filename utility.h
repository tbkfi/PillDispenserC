// PILLDISPENSERC
// utility.h
#ifndef UTILITY_H
#define UTILITY_H

#include <stdint.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "statemachine.h"

#define PIN_SW1 7
#define PIN_SW2 8
#define PIN_SW3 9
#define PIN_LED1 20
#define PIN_LED2 21
#define PIN_LED3 22
#define PIN_STEPPER1 2
#define PIN_STEPPER2 3
#define PIN_STEPPER3 6
#define PIN_STEPPER4 13
#define PIN_PIEZO 27		// ADC1 port
#define PIN_OPTOFORK 28		// ADC1 port
#define PIN_UART_TX 4		// UART1 port
#define PIN_UART_RX 5		// UART1 port
#define PIN_I2C_SDA 14		// I2C1 port
#define PIN_I2C_SCL 15		// I2C1 port

#define I2C_NMBR i2c1
#define I2C_BAUDRATE_HZ (100 * 1000)	// 100kHz

#define PILL_SLOTS 8					// Slots in turning wheel
#define PILL_DROP_INTERVAL_US (30 * 1000000)		// Dispense interval (30s)
#define PILL_DROP_TIMEOUT_US (20 * 1000000 / 100)	// Expected pill drop window (~90ms)
#define OPTICAL_ADC 2					// Optical fork ADC number
#define OPTICAL_THRESHOLD 512				// Optical fork detection threshold

#define STEPPER_EXPECTED_STEPS 4096					// Expected total steps per revolution
#define STEPPER_INDEX_COUNT 8						// Steps in one logical revolution
#define STEPPER_COIL_US 1250						// Coil ON duration (microsecond)
#define STEPPER_OFFSET_STEPS ( (STEPPER_EXPECTED_STEPS/PILL_SLOTS) / 4)	// Magical '4' from real world tolerance

#define SW_DEBOUNCE_MS 50
#define LED_BLINK_SPEED_US (750 * 1000000 / 1000) // 750ms

// UART0 -> Serial debugging
// UART1 -> LoRa E5-HF module
#define IUART_NUM 1
#define IUART_TX_PIN 4
#define IUART_RX_PIN 5
#define IUART_BAUDRATE 9600
#define LORA_TIMEOUT_MS 500
#define LORA_TIMEOUT_US (LORA_TIMEOUT_MS * 1000)
#define BUFFER_LEN 256

#define NETJOIN_TIMEOUT_US (20 * 1000000)		// Netjoin timeout
#define MSG_TIMEOUT_US (10 * 1000000)			// MSG send timeout
#define LORA_APPKEY "866199e0b8fc11fb6c9d06e2a505324b"	// topic: tbkdemo


// Initialisation functions
void init_sw(void);
void init_led(void);
void init_stepper(void);
void init_optofork(void);
void init_piezo(void);

// General functions
bool sw_press(uint pin);
bool blink_leds(sm_data *data);
bool blink_leds_err(sm_data *data);
void run_stepper(int delta, sm_data *data);
void print_sm_data(sm_data *data);

uint16_t crc16(const uint8_t *pData, size_t len);
void print_raw_buffer(uint8_t *buffer, size_t len);

// LoRa
bool lora_status(void);
bool lora_connect_to_network(void);
bool lora_send_msg(char *message);

#endif

