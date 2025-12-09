#include "../lib/timer_2.h"
#include "../lib/gpio_initialization.h"


void tim2_ch1_init(void)
{
    // 1. Enable TIM2 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // 2. Configure PA0 as AF1 (TIM2_CH1)
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    GPIOA->MODER &= ~(3UL << (0*2));
    GPIOA->MODER |=  (2UL << (0*2)); // Alternate function
    GPIOA->OTYPER &= ~(1UL << 0);    // Push-pull
    GPIOA->OSPEEDR |= (2UL << (0*2)); // High speed
    GPIOA->PUPDR &= ~(3UL << (0*2)); // No pull-up/pull-down
    GPIOA->AFR[0] &= ~(0xF << (0*4));
    GPIOA->AFR[0] |= (1UL << (0*4));   // AF1 TIM2_CH1

    // 3. Timer settings
    TIM2->PSC = 83;    // Prescaler
    TIM2->ARR = 1000;  // Auto-reload -> PWM period

    // 4. PWM mode 1, enable preload
    TIM2->CCMR1 &= ~(7UL << 4);
    TIM2->CCMR1 |= (6UL << 4);       // OC1M = 110
    TIM2->CCMR1 |= TIM_CCMR1_OC1PE;  // Preload enable

    TIM2->CCR1 = 300; // 30% duty cycle

    // 5. Enable CH1 output
    TIM2->CCER |= TIM_CCER_CC1E;

    // 6. Enable auto-reload preload
    TIM2->CR1 |= TIM_CR1_ARPE;

    // 7. Generate an update event to load registers
    TIM2->EGR = TIM_EGR_UG;

    // 8. Start the timer
    TIM2->CR1 |= TIM_CR1_CEN;
}

void tim2_ch2_init()
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    GPIOA->MODER &= ~(3UL << (5 * 2));
    GPIOA->MODER |=  (2UL << (5 * 2));     // AF mode
    GPIOA->OTYPER &= ~(1UL << 5);    // Push-pull
    GPIOA->OSPEEDR |= (2UL << (5*2)); // High speed
    GPIOA->PUPDR &= ~(3UL << (5*2)); // No pull-up/pull-down
    GPIOA->AFR[0] &= ~(0xF << (5*4));
    GPIOA->AFR[0] |= (1UL << (5*4));   // AF1 TIM2_CH2

    // 3. Timer settings
    TIM2->PSC = 83;    // Prescaler
    TIM2->ARR = 1000;  // Auto-reload -> PWM period

    // 4. PWM mode 1, enable preload
    TIM2->CCMR1 &= ~(7UL << 12);
    TIM2->CCMR1 |= (6UL << 12);       // OC1M = 110
    TIM2->CCMR1 |= TIM_CCMR1_OC2PE;  // Preload enable

    TIM2->CCR2 = 300; // 30% duty cycle

    // 5. Enable CH1 output
    TIM2->CCER |= TIM_CCER_CC2E;

    // 6. Enable auto-reload preload
    TIM2->CR1 |= TIM_CR1_ARPE;

    // 7. Generate an update event to load registers
    TIM2->EGR = TIM_EGR_UG;

    // 8. Start the timer
    TIM2->CR1 |= TIM_CR1_CEN;
}