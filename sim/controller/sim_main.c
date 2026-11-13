#include "controller/main_function.h"

// Same function the firmware's main() calls after mcu_init() and uart_init()
void state_machine_run(void);

void sim_main(void)
{
    state_machine_run();
}
