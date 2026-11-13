/* src/common/assert_handler.c */
#include "common/assert_handler.h"
#include "drivers/stm32f411_regs.h"
#include "drivers/tb6612fng.h"
#include "drivers/uart.h"

void assert_handler(const char *file, int line) {
    __disable_irq();
    tb6612fng_stop(); /* Immediately stop motors on fault! */
    uart_trace_assert(file, line);
    RCC->AHB1ENR |= (1U << 2); /* Ensure GPIOC clock is enabled */
    GPIOC->MODER = (GPIOC->MODER & ~(3U << 26)) | (1U << 26);
    while (1) {
        GPIOC->ODR ^= (1U << 13); /* Rapidly blink PC13 LED on fault */
        for (volatile uint32_t i = 0; i < 250000; i++) {}
    }
}
