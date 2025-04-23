// PillDispenserC
// statemachine.h
#ifndef STATEMACHINE_H // Include guard (begin)
#define STATEMACHINE_H

#include <stdint.h>
#include <stdbool.h>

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
#define PIN_PIEZO 27		// ADC_1 port
#define PIN_OPTOFORK 28		// ADC_1 port

#define PIN_UART_TX 4		// UART1 port
#define PIN_UART_RX 5		// UART1 port

#define PIN_I2C_SDA 16		// I2C0 port
#define PIN_I2C_SCL 17		// I2C0 port
#define I2C_NMBR i2c0
#define I2C_BAUDRATE_HZ (100 * 1000)	// 100kHz


#define CLK_DIV 125						// Speed divisor
#define CLK_WRAP 999					// N+1 resolution
#define LED_BLINK_SPEED_US (1 * 500000)// Led blink speed (0.5s)

#define PILL_SLOTS 8					// Slots in turning wheel
#define PILL_INTERVAL (15 * 1000000)		// Dispense interval (30s)
#define PILL_DROP_T_US (5 * 1000000 / 10)	// Expected pill drop window
#define OPTICAL_ADC 2					// Optical fork ADC number
#define OPTICAL_THRESHOLD 512			// Optical fork detection threshold

#define STEPPER_EXPECTED_STEPS 4096		// Expected total steps per revolution
#define STEPPER_INDEX_COUNT 8			// Steps in one logical revolution
#define STEPPER_COIL_US 1250			// Coil ON duration (microsecond)
#define STEPPER_OFFSET_STEPS (STEPPER_EXPECTED_STEPS / PILL_SLOTS / 4)	// Magical '4' from real world tolerance


typedef enum {
	STATE_INIT,		// Device & Component initialisation
	STATE_UNCALIB,	// Device is waiting for calib to begin
	STATE_CALIBF,	// Device calibration failed, informing user
	STATE_CALIB,	// Device is currently calibrating
	STATE_READY,	// Device is waiting for signal to start operating
	STATE_OPER,		// Device is dispensing pills
	STATE_DROPF,	// Dropping pill failed
} sm_state_t;

typedef struct {
	sm_state_t state;				// Current state
	uint8_t stepper_index;			// Current gear index (0-7)
	uint16_t rev_step_total;		// Number of total steps in revolution
	uint16_t rev_step_current;		// Number of steps along current revolution
	uint8_t pill_slot;				// Current pill slot position
	uint32_t time_prev_pill;		// When was previous pill dispensed
	bool pill_dropped;				// Did the pill drop?
	bool led_shine;					// Are the leds shining?
	uint32_t led_last_trigger;		// When was leds last triggered?
} sm_data;

// External functions
void init_statemachine(sm_data *data); 
void run_statemachine(sm_data *data);

// Internal functions
static sm_state_t state_init(void);
static sm_state_t state_uncalib(void);
static sm_state_t state_calib(sm_data *data);
static sm_state_t state_calibf(sm_data *data);
static sm_state_t state_ready(sm_data *data);
static sm_state_t state_oper(sm_data *data);
static sm_state_t state_dropf(sm_data *data);

#endif // Include guard (end)
