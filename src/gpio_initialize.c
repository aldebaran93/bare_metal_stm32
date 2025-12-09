#include "stm32f401xe.h"
#include "../lib/gpio_initialization.h"


void initialize_pin13(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    for (volatile int i = 0; i < 1000; i++);

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    for (volatile int i = 0; i < 1000; i++);

    GPIOC->MODER &= ~(3UL << (13*2));
    GPIOC->MODER |= (0UL << (13*2));

    // Clear EXTI13 bits
    SYSCFG->EXTICR[3] &= ~(0xF << ((13 - 12) * 4));
    // Set EXTI13 to port C (value = 0b0010)
    SYSCFG->EXTICR[3] |=  (0x2 << ((13 - 12) * 4));

    EXTI->RTSR &= ~(1UL << 13);
    EXTI->FTSR |= (1UL << 13);

    // unmask the EXTI line on PC13
    EXTI->IMR |= (1UL << 13);     // Unmask EXTI13 interrupt
    NVIC_EnableIRQ(EXTI15_10_IRQn);
    NVIC_SetPriority(EXTI15_10_IRQn, 2);
}

void initialize_pa5(void)
{
    /* Configure system clocks */

    /*enable clock for GPIOA*/
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    // delay to let the clock be initialized
    for(volatile int i = 0; i <= 5000000; i++);
    /*set GPIO on pin PA5 as general output purpose*/
    GPIOA->MODER &= ~(3UL << (5*2));
    GPIOA->MODER |= (1UL << (5*2));
}

