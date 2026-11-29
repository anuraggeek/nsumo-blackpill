#ifndef SIM_IR_REMOTE_H
#define SIM_IR_REMOTE_H

#ifdef __cplusplus
extern "C" {
#endif

// "Presses" OK on the simulated IR remote (called when SPACE is pressed).
// First press starts the match (WAIT -> SEARCH), the next one stops the robot (MANUAL).
void sim_ir_remote_press_ok(void);

#ifdef __cplusplus
}
#endif

#endif // SIM_IR_REMOTE_H
