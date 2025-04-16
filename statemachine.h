// STATEMACHINE.H
#include <stdbool.h>
#define PIN_LED1 21
#define PIN_LED2 22
#define PIN_LED3 23
#define PIN_SW1 7
#define PIN_SW2 8
#define PIN_SW3 9
#define PIN_STEPPER1 2
#define PIN_STEPPER2 3
#define PIN_STEPPER3 6
#define PIN_STEPPER4 13
#define PIN_OPTOFORK 28

#define CLK_DIV 125		// Speed divisor
#define CLK_WRAP 999	// N+1 resolution

#define STEPPER_GEARS 8				// Logical gear-count
#define STEPPER_RES_PER_PHASE 512	// Number of p
#define STEPPER_COIL_US 1250		// Coil-on duration (microsecond)
#define STEPPER_OFFSET 4			// Divisor of logical steps per slot

#define PILL_SLOTS 8
#define PILL_INTERVAL (30 * 1000000)	// Dispense interval (30s)


typedef enum {
	stINIT,		// Initialisation on RESET
	stUNCALIB,	// Waiting to start
	stCALIB,	// Calibrating wheel
	stWAIT,		// Ready to begin OPER
	stOPER,		// Dispensing pills
} sm_state;

typedef struct State State;
typedef void (*StateFunc)(State *self);

struct State {
// State Machine Data
	StateFunc current;
	StateFunc next;
};

bool smInit(void);
bool smUncalib(void);
void smWait(State sm);
void smCalib(State sm);
void smReady(State sm);
void smOper(State sm);

