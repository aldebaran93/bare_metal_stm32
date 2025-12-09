/* src/system_stm32f4xx.c
   Override CMSIS SystemInit to set up PLL -> 84 MHz (HSI as PLL source)
*/
#include "stm32f401xe.h"    /* device header with RCC/FLASH definitions */
#include <stdint.h>

extern uint32_t SystemCoreClock; /* CMSIS global */

/* Simple timeout helper */
static int wait_for_flag(volatile uint32_t *reg, uint32_t mask, uint32_t val, uint32_t timeout)
{
    while (timeout--)
    {
        if (((*reg) & mask) == val) return 0;
    }
    return -1;
}

/* Example clock setup: HSI (16 MHz) -> PLL -> SYSCLK = 84 MHz */
void SystemClock_Config(void)
{
    /* 1) Enable HSI and wait until ready */
    RCC->CR |= RCC_CR_HSION;
    if (wait_for_flag(&RCC->CR, RCC_CR_HSIRDY, RCC_CR_HSIRDY, 1000000U) != 0)
    {
        /* HSI didn't start; bail out using whatever clock is available */
        SystemCoreClock = 16000000U;
        return;
    }

    /* 2) Configure Flash: enable prefetch and instruction/data cache and set latency */
    /* Clear latency bits (bits[2:0]) then set 2 wait states for 84 MHz */
    FLASH->ACR &= ~0x7U;
    FLASH->ACR |= 2U; /* 2 WS */
    /* Enable caches + prefetch for performance */
#ifdef FLASH_ACR_PRFTEN
    FLASH->ACR |= FLASH_ACR_PRFTEN;
#endif
#ifdef FLASH_ACR_ICEN
    FLASH->ACR |= FLASH_ACR_ICEN;
#endif
#ifdef FLASH_ACR_DCEN
    FLASH->ACR |= FLASH_ACR_DCEN;
#endif

    /* 3) Disable PLL before configuration */
    RCC->CR &= ~RCC_CR_PLLON;
    if (wait_for_flag(&RCC->CR, RCC_CR_PLLRDY, 0U, 1000000U) != 0)
    {
        /* If PLL_RDY doesn't clear in time, continue anyway (may be already off) */
    }

    /* 4) Configure PLL:
         VCO = (HSI / PLLM) * PLLN
         SYSCLK = VCO / PLLP
       We want: SYSCLK = 84 MHz using HSI = 16 MHz.
       Choose: PLLM = 16, PLLN = 336, PLLP = 4 -> (16/16)*336/4 = 84 MHz
    */
    const uint32_t PLLM = 16U;
    const uint32_t PLLN = 336U;
    const uint32_t PLLP = 4U; /* allowed values: 2,4,6,8 */
    const uint32_t PLLQ = 7U; /* for peripherals (USB, etc.) */

    /* Build PLLCFGR value:
       PLLM[5:0] -> bits 5:0
       PLLN[14:6] -> bits 14:6
       PLLP -> bits 17:16 encoded as (PLLP/2 - 1)
       PLLSRC -> 0 for HSI, 1 for HSE (we keep 0 here for HSI)
       PLLQ[27:24] -> bits 27:24
    */
    uint32_t pllp_bits = ((PLLP / 2U) - 1U) << 16;
    uint32_t pllcfgr = (PLLM & 0x3FU)
                     | ((PLLN & 0x1FFU) << 6)
                     | pllp_bits
                     | ((PLLQ & 0x0FU) << 24);
    /* If you want HSE as source: OR RCC_PLLCFGR_PLLSRC (1<<22) */

    RCC->PLLCFGR = pllcfgr;

    /* 5) Enable PLL and wait until ready */
    RCC->CR |= RCC_CR_PLLON;
    if (wait_for_flag(&RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY, 1000000U) != 0)
    {
        /* PLL didn't lock. Fall back to HSI */
        SystemCoreClock = 16000000U;
        return;
    }

    /* 6) Select PLL as system clock */
    RCC->CFGR &= ~RCC_CFGR_SW;            /* clear SW bits */
    RCC->CFGR |= RCC_CFGR_SW_PLL;        /* select PLL */
    if (wait_for_flag(&RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_PLL, 1000000U) != 0)
    {
        /* switch failed; fallback to HSI */
        SystemCoreClock = 16000000U;
        return;
    }

    /* 7) Update SystemCoreClock global (used by SysTick, delay libs, etc.) */
    SystemCoreClock = 84000000U;
}