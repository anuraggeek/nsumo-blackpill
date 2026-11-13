// Simulated IR remote: "presses" one button after a delay to start the match
#include "drivers/ir_remote.h"
#include "microcontroller_c_bindings.h"
#include <stdbool.h>

// Sumo rules: the robot must wait before it moves
#define START_DELAY_MS (3000U)

void ir_remote_init(void)
{
}

ir_cmd_e ir_remote_get_cmd(void)
{
    static bool start_sent = false;

    /* The state machine calls this once per loop iteration. Sleep one physics
     * step here so the loop runs at about 1 kHz instead of using a full CPU core. */
    sleep_ms(1);

    if (!start_sent && millis() >= START_DELAY_MS) {
        start_sent = true;
        return IR_CMD_OK;
    }
    return IR_CMD_NONE;
}
