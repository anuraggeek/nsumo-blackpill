// Simulated assert handler: print where it happened and park the controller
#include "common/assert_handler.h"
#include "drivers/tb6612fng.h"
#include "microcontroller_c_bindings.h"
#include <stdio.h>

void assert_handler(const char *file, int line)
{
    tb6612fng_stop();
    printf("[ASSERT] %s:%d\n", file, line);
    fflush(stdout);
    while (1) {
        // Must keep calling a binding so the simulator can stop this thread
        sleep_ms(100);
    }
}
