/* Src/main.c */
#include "drivers/mcu_init.h"
#include "drivers/io.h"
#include "drivers/uart.h"
#include "drivers/adc.h"
#include "drivers/ir_remote.h"
#include "drivers/tb6612fng.h"
#include "drivers/vl53l0x.h"
#include "app/state_common.h"

void state_machine_run(void);

int main(void) {
    mcu_init();

    /* --- STEP 1: LED BLINK BRING-UP TEST --- */
    while (1) {
        io_set_out(IO_TEST_LED, IO_OUT_LOW);  /* PC13 LED ON */
        busy_wait_ms(250);
        io_set_out(IO_TEST_LED, IO_OUT_HIGH); /* PC13 LED OFF */
        busy_wait_ms(250);
    }

    /* --- FULL ROBOT STATE MACHINE (Uncomment when all hardware tests pass) --- */
    // uart_init();
    // state_machine_run();

    return 0;
}
