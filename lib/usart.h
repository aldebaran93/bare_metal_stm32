#include "stm32f401xe.h"

void usart2_init(uint32_t baud);
void usart2_send_str(const char *s);
void usart2_send_char(char c);