// PILLDISPENSERC
// statemachine.h
#ifndef STATEMACHINE_H
#define STATEMACHINE_H

#include <stdint.h>
#include <stdbool.h>

#define SM_MAGIC 0x4F		// magic byte value
#define SM_ADDR	 (15*64)	// memory address of sm_data (pagenr * pagesize)
#define SM_DLEN	 (22+2)		// bytelength of sm_data + crc16


typedef enum {
	STATE_INIT,	// Device & Component initialisation
	STATE_UNCALIB,	// Device is waiting for calib to begin
	STATE_CALIBF,	// Device calibration failed, informing user
	STATE_CALIB,	// Device is currently calibrating
	STATE_READY,	// Device is waiting for signal to start operating
	STATE_OPER,	// Device is dispensing pills
	STATE_DROPF,	// Dropping pill failed
} sm_state_t;

typedef struct {
	uint8_t magic;			// Magic byte (validation)
	sm_state_t state;		// Current state
	uint32_t time_current;		// Current system uptime
	uint8_t stepper_index;		// Current gear index (0-7)
	uint16_t rev_step_total;	// Steps per rev.
	uint16_t rev_step_current;	// Steps along rev.
	uint8_t pill_slot;		// Current pill slot position
	uint32_t time_prev_pill;	// When was previous pill dispensed
	uint32_t led_last_trigger;	// When were leds last triggered
	bool network_joined;		// Is device joined to network
	bool turning;			// Is wheel turning
} sm_data;

// External functions
void init_statemachine(sm_data *data);
void run_statemachine(sm_data *data);

// Internal functions
static sm_state_t state_init(sm_data *data);
static sm_state_t state_uncalib(sm_data *data);
static sm_state_t state_calib(sm_data *data);
static sm_state_t state_calibf(sm_data *data);
static sm_state_t state_ready(sm_data *data);
static sm_state_t state_oper(sm_data *data);
static sm_state_t state_dropf(sm_data *data);

#endif

