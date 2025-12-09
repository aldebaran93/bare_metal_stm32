/* reaction_timer_16mhz.c
   Bare-metal Reaction Timer Game for Nucleo-F401RE (HSI = 16 MHz)
   - PA5 LED
   - PC13 USER button (active low, uses internal pull-up)
   - TIM2 1 ms timebase
   - USART2 (PA2 TX) prints results to ST-LINK VCP at 115200
*/

#include "stm32f401xe.h"

volatile uint8_t button_pressed = 0;
volatile uint32_t ms_ticks = 0;

/* ---------------------- UART2 (TX only) ---------------------- */
static void uart2_init(void)
{
    /* Enable clocks: GPIOA and USART2 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    /* Configure PA2 as AF7 (USART2_TX) */
    GPIOA->MODER &= ~(3U << (2 * 2));
    GPIOA->MODER |=  (2U << (2 * 2));       // AF mode
    GPIOA->AFR[0] &= ~(0xFUL << (2 * 4));
    GPIOA->AFR[0] |=  (7U << (2 * 4));      // AF7 = USART2

    /* Ensure oversampling by 16 */
    USART2->CR1 &= ~USART_CR1_OVER8;

    /* BRR for 115200 @ APB1 = 16 MHz:
       USARTDIV = 16_000_000 / 115200 = 138.888...
       Mantissa = 138 (0x8A)
       Fraction = 0.888... * 16 = 14 (0xE)
       BRR = 0x08AE
    */
    USART2->BRR = 0x8B;

    /* Enable transmitter and USART */
    USART2->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void uart2_write_char(char c)
{
    while (!(USART2->SR & USART_SR_TXE)) { }
    USART2->DR = (uint16_t)c;
}

static void uart2_write_str(const char *s)
{
    while (*s) uart2_write_char(*s++);
}

static void uart2_write_uint(uint32_t v)
{
    char buf[12];
    int i = 0;
    if (v == 0) { uart2_write_char('0'); return; }
    while (v > 0 && i < (int)sizeof(buf)) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }
    while (i--) uart2_write_char(buf[i]);
}

/* ---------------------- Simple LCG random ---------------------- */
static uint32_t seed = 123456789;
static uint32_t random_delay_ms(void)
{
    seed = seed * 1664525u + 1013904223u;
    return 1000u + (seed % 2000u);   // 1000..2999 ms
}

/* ---------------------- EXTI13 ISR (button) ---------------------- */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & (1U << 13)) {
        EXTI->PR = (1U << 13);        // clear pending
        button_pressed = 1;
    }
}

/* ---------------------- TIM2 (1 ms tick) ---------------------- */
void TIM2_IRQHandler(void)
{
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR &= ~TIM_SR_UIF;
        ms_ticks++;
    }
}

static void timer2_init_1ms(void)
{
    /* Enable TIM2 clock */
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    /* Configure TIM2 for 1 ms tick when APB1 timer clock = 16 MHz:
       PSC = 16 - 1 => timer clock = 1 MHz
       ARR = 1000 - 1 => update every 1000 ticks => 1 kHz (1 ms)
    */
    TIM2->PSC = 16U - 1U;
    TIM2->ARR = 1000U - 1U;
    TIM2->DIER |= TIM_DIER_UIE;    // update interrupt enable
    TIM2->CR1 |= TIM_CR1_CEN;      // enable counter

    NVIC_SetPriority(TIM2_IRQn, 3);
    NVIC_EnableIRQ(TIM2_IRQn);
}

/* ---------------------- GPIO + EXTI init ---------------------- */
static void gpio_exti_init(void)
{
    /* Enable GPIOA and GPIOC clocks */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;

    /* PA5 LED: general purpose output (push-pull) */
    GPIOA->MODER &= ~(3U << (5 * 2));
    GPIOA->MODER |=  (1U << (5 * 2));
    GPIOA->OTYPER &= ~(1U << 5);
    GPIOA->OSPEEDR |= (2U << (5 * 2));
    GPIOA->PUPDR &= ~(3U << (5 * 2));

    /* PC13 Button: input with pull-up (user button on Nucleo is active low) */
    GPIOC->MODER &= ~(3U << (13 * 2));     // input
    GPIOC->PUPDR &= ~(3U << (13 * 2));
    GPIOC->PUPDR |=  (1U << (13 * 2));     // pull-up

    /* EXTI13 -> Port C */
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG->EXTICR[3] &= ~(0xFU << 4);
    SYSCFG->EXTICR[3] |=  (2U << 4);       // 2 = port C for EXTI13

    /* Configure EXTI: unmask, falling-edge trigger */
    EXTI->IMR  |= (1U << 13);
    EXTI->FTSR |= (1U << 13);
    EXTI->RTSR &= ~(1U << 13);

    /* Clear any pending and enable NVIC */
    EXTI->PR = (1U << 13);
    NVIC_SetPriority(EXTI15_10_IRQn, 2);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* ---------------------- MAIN ---------------------- */
int main(void)
{
    /* Setup */
    gpio_exti_init();

    /* small startup wait so terminal and host settle */
    for (volatile int i = 0; i < 200000; i++);

    uart2_init();

    /* small wait after uart init */
    for (volatile int i = 0; i < 200000; i++);

    timer2_init_1ms();

    uart2_write_str("Reaction Timer Started\r\n");
    uart2_write_str("Press button after LED lights. Good luck!\r\n");

    while (1) {
        /* Random wait before lighting the LED */
        uint32_t wait_ms = random_delay_ms();

        /* LED off (idle) */
        GPIOA->ODR &= ~(1U << 5);

        /* Wait using ms_ticks (interrupt driven) */
        uint32_t t0 = ms_ticks;
        while ((ms_ticks - t0) < wait_ms) {
            __WFI();
            /* If user cheats by pressing early, consume and ignore */
            if (button_pressed) { button_pressed = 0; /* ignore early */ }
        }

        /* Turn LED ON and start measuring */
        button_pressed = 0;
        GPIOA->ODR |= (1U << 5);
        uint32_t start = ms_ticks;

        /* Wait for press (button active-low) */
        while (!button_pressed) { __WFI(); }

        uint32_t reaction = ms_ticks - start;

        /* Debounce: clear flag and small delay */
        button_pressed = 0;
        for (volatile int d = 0; d < 50000; d++);

        /* Report result */
        uart2_write_str("Reaction Time: ");
        uart2_write_uint(reaction);
        uart2_write_str(" ms\r\n");

        /* short pause before next round */
        for (volatile int d = 0; d < 200000; d++);
    }
}
