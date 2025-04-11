// STATEMACHINE.H

typedef enum {
	stInit,		// Initialisation on RESET
	stWait,		// Waiting to start
	stCalib,	// Calibrating wheel
	stReady,	// Ready to begin OPER
	stOper,		// Dispensing pills
} sm_state;

typedef struct State State;
typedef void (*StateFunc)(State *self);

struct State {
// State Machine Data
	StateFunc current;
	StateFunc next;
};

void smInit(State sm);
void smWait(State sm);
void smCalib(State sm);
void smReady(State sm);
void smOper(State sm);

