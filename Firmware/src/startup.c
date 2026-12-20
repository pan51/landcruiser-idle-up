/* Minimaler Startcode STM32G431 (Cortex-M4F) */
#include <stdint.h>
#include "stm32g4xx.h"

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
int main(void);

void Default_Handler(void)
{
    GPIOA->BSRR = (1u << (8u + 16u));   /* Ladungspumpe aus -> Relais faellt ab */
    DAC1->CR = 0;                        /* DAC aus: R32/R33 ziehen die Ausgaenge auf
                                            0 V (wirkt nur, falls K1 klebt)       */
    for (;;) { }                         /* Watchdog setzt zurueck              */
}

void Reset_Handler(void)
{
    uint32_t *s = &_sidata, *d = &_sdata;
    while (d < &_edata) *d++ = *s++;
    for (d = &_sbss; d < &_ebss; ) *d++ = 0;
    SCB->CPACR |= (0xFu << 20);         /* FPU einschalten */
    __DSB(); __ISB();
    main();
    Default_Handler();
}

void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));

#define N_IRQ 102
typedef void (*vec_t)(void);
__attribute__((section(".isr_vector"), used))
const vec_t g_vectors[16 + N_IRQ] = {
    (vec_t)&_estack, Reset_Handler, NMI_Handler, HardFault_Handler,
    MemManage_Handler, BusFault_Handler, UsageFault_Handler, 0, 0, 0, 0,
    SVC_Handler, DebugMon_Handler, 0, PendSV_Handler, SysTick_Handler,
    [16 ... 16 + N_IRQ - 1] = Default_Handler,
};
