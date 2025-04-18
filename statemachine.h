// PillDispenserC
// statemachine.h
#ifndef STATEMACHINE_H // Include guard (begin)
#define STATEMACHINE_H

#include <stdint.h>

#define PIN_SW1 7
#define PIN_SW2 8
#define PIN_SW3 9
#define PIN_LED1 21
#define PIN_LED2 22
#define PIN_LED3 23
#define PIN_STEPPER1 2
#define PIN_STEPPER2 3
#define PIN_STEPPER3 6
#define PIN_STEPPER4 13
#define PIN_OPTOFORK 28

#define CLK_DIV 125		// Speed divisor
#define CLK_WRAP 999	// N+1 resolution

#define PILL_SLOTS 8					// Slots in turning wheel
#define PILL_INTERVAL (30 * 1000000)	// Dispense interval (30s)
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
} sm_state_t;

typedef struct {
	sm_state_t state;				// Current state
	uint8_t stepper_index;			// Current gear index (0-7)
	uint16_t rev_step_total;		// Number of total steps in revolution
	uint16_t rev_step_current;		// Number of steps along current revolution
	uint8_t pill_slot;				// Current pill slot position
	uint32_t time_prev_pill;		// When was previous pill dispensed
} sm_data;

// External functions
void init_statemachine(sm_data *data); 
void run_statemachine(sm_data *data);

// Internal functions
static sm_state_t state_init(void);
static sm_state_t state_uncalib(void);
static sm_state_t state_calib(sm_data *data);
static sm_state_t state_calibf(void);
static sm_state_t state_ready(sm_data *data);
static sm_state_t state_oper(sm_data *data);

#endif // Include guard (end)
