/* Src/main.c — Stage 5: TB6612FNG motor test */
#include "drivers/mcu_init.h"
#include "drivers/io.h"
#include "drivers/tb6612fng.h"

#define TEST_DUTY 35 /* % speed; raise to 60 if motors only hum */

static void drive_both(tb6612fng_mode_e mode, uint8_t duty)
{
    tb6612fng_set_mode(TB6612FNG_LEFT, mode);
    tb6612fng_set_mode(TB6612FNG_RIGHT, mode);
    tb6612fng_set_pwm(TB6612FNG_LEFT, duty);
    tb6612fng_set_pwm(TB6612FNG_RIGHT, duty);
}

int main(void)
{
    mcu_init();
    tb6612fng_init(); /* sets up PWM on PB8/PB9 and stops both motors */

    while (1) {
        /* Forward 2 s, LED on */
        io_set_out(IO_TEST_LED, IO_OUT_LOW);
        drive_both(TB6612FNG_MODE_FORWARD, TEST_DUTY);
        busy_wait_ms(2000);

        /* Stop 1 s, LED off */
        io_set_out(IO_TEST_LED, IO_OUT_HIGH);
        tb6612fng_stop();
        busy_wait_ms(1000);

        /* Reverse 2 s, LED on */
        io_set_out(IO_TEST_LED, IO_OUT_LOW);
        drive_both(TB6612FNG_MODE_REVERSE, TEST_DUTY);
        busy_wait_ms(2000);

        /* Stop 1 s, LED off */
        io_set_out(IO_TEST_LED, IO_OUT_HIGH);
        tb6612fng_stop();
        busy_wait_ms(1000);
    }

    return 0;
}
