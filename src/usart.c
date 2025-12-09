#include "../lib/usart.h"

void usart2_init(uint32_t baud)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    /* PA2 and PA3 to AF7 */
    GPIOA->MODER &= ~(3UL << (2*2));
    GPIOA->MODER |=  (2UL << (2*2));

    GPIOA->MODER &= ~(3UL << (3*2));
    GPIOA->MODER |=  (2UL << (3*2));

    GPIOA->AFR[0] &= ~((0xF << (2*4)) | (0xF << (3*4)));
    GPIOA->AFR[0] |=  ((7 << (2*4)) | (7 << (3*4)));

    /* Correct BRR for 115200 baud, APB1=42MHz */
    if (baud == 115200)
    {
        USART2->BRR = 0x08AE;   // CORRECT VALUE
    }
    else
    {
        uint32_t pclk1 = SystemCoreClock / 2;
        USART2->BRR = (pclk1 + (baud/2)) / baud;
    }

    USART2->CR1 = USART_CR1_TE | USART_CR1_RE;  // enable TX + RX
    USART2->CR1 |= USART_CR1_UE;                // enable USART

    while (!(USART2->SR & USART_SR_TXE));        // wait until ready
}

void usart2_send_char(char c)
{
    while (!(USART2->SR & USART_SR_TXE)); /* wait until TX data register empty */
    USART2->DR = (uint8_t)c;
}

void usart2_send_str(const char *s)
{
    while (*s)
    {
        usart2_send_char(*s++);
    }    
}


