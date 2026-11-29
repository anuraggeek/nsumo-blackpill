// Simulated IR remote: the SPACE key in the simulator window is the OK button
#include "drivers/ir_remote.h"
#include "controller/sim_ir_remote.h"
#include "microcontroller_c_bindings.h"
#include <stdatomic.h>

// Written by the window thread (key press), read by the controller thread
static atomic_int pending_cmd = IR_CMD_NONE;

void sim_ir_remote_press_ok(void)
{
    atomic_store(&pending_cmd, IR_CMD_OK);
}

void ir_remote_init(void)
{
    atomic_store(&pending_cmd, IR_CMD_NONE);
}

ir_cmd_e ir_remote_get_cmd(void)
{
    /* The state machine calls this once per loop iteration. Sleep one physics
     * step here so the loop runs at about 1 kHz instead of using a full CPU core. */
    sleep_ms(1);

    // Each key press is reported once, like one received IR message
    return (ir_cmd_e)atomic_exchange(&pending_cmd, IR_CMD_NONE);
}
