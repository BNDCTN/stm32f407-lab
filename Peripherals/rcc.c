/*
 * rcc.c
 */

#include "rcc.h"
#include "fault.h"
#include "stm32f407xx.h"

// About 100 ms at 16 MHz and -O0. HSE needs about 2 ms to start.
#define RCC_TIMEOUT_ITERATIONS 50000U

static uint8_t Rcc_GetPllpConfig(uint8_t divider);
static uint8_t Rcc_GetHpreConfig(uint32_t divider);
static uint8_t Rcc_GetPpreConfig(uint32_t divider);
static bool Rcc_IsPowerOfTwo(uint32_t value);
static uint8_t Rcc_Log2(uint32_t value);
static bool Rcc_WaitValue(volatile const uint32_t *reg,
                          uint32_t mask,
                          uint32_t expectedValue);

bool Rcc_StartPll168MHz(void)
{
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY)
        | FLASH_ACR_PRFTEN
        | FLASH_ACR_ICEN
        | FLASH_ACR_DCEN
        | FLASH_ACR_LATENCY_5WS;

    if (!Rcc_WaitValue(&FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS)) {
        return false;
    }

    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)RCC->APB1ENR;

    RCC->CR |= RCC_CR_HSION;

    if (!Rcc_WaitValue(&RCC->CR, RCC_CR_HSIRDY, RCC_CR_HSIRDY)) {
        return false;
    }

    RCC->CFGR &= ~RCC_CFGR_SW;

    if (!Rcc_WaitValue(&RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_HSI)) {
        return false;
    }

    RCC->CFGR &= ~(RCC_CFGR_HPRE
        | RCC_CFGR_PPRE1
        | RCC_CFGR_PPRE2);

    SystemCoreClockUpdate();

    RCC->CR |= RCC_CR_HSEON;

    if (!Rcc_WaitValue(&RCC->CR, RCC_CR_HSERDY, RCC_CR_HSERDY)) {
        return false;
    }

    RCC->CR &= ~RCC_CR_PLLON;

    if (!Rcc_WaitValue(&RCC->CR, RCC_CR_PLLRDY, 0U)) {
        return false;
    }

    uint32_t pllConfig = (4U << RCC_PLLCFGR_PLLM_Pos)
        | (168U << RCC_PLLCFGR_PLLN_Pos)
        | (Rcc_GetPllpConfig(2) << RCC_PLLCFGR_PLLP_Pos)
        | RCC_PLLCFGR_PLLSRC_HSE
        | (7U << RCC_PLLCFGR_PLLQ_Pos);

    uint32_t pllMask = RCC_PLLCFGR_PLLM
        | RCC_PLLCFGR_PLLN
        | RCC_PLLCFGR_PLLP
        | RCC_PLLCFGR_PLLSRC
        | RCC_PLLCFGR_PLLQ;

    RCC->PLLCFGR = (RCC->PLLCFGR & ~pllMask) | pllConfig;

    PWR->CR |= PWR_CR_VOS;

    RCC->CR |= RCC_CR_PLLON;

    if (!Rcc_WaitValue(&RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY)) {
        return false;
    }

    if (!Rcc_WaitValue(&PWR->CSR, PWR_CSR_VOSRDY, PWR_CSR_VOSRDY)) {
        return false;
    }

    uint32_t cfgMask = RCC_CFGR_HPRE
        | RCC_CFGR_PPRE1
        | RCC_CFGR_PPRE2;

    uint32_t cfgValue = (Rcc_GetHpreConfig(1) << RCC_CFGR_HPRE_Pos)
        | (Rcc_GetPpreConfig(4) << RCC_CFGR_PPRE1_Pos)
        | (Rcc_GetPpreConfig(2) << RCC_CFGR_PPRE2_Pos);

    RCC->CFGR = (RCC->CFGR & ~cfgMask) | cfgValue;

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW)
        | RCC_CFGR_SW_PLL;

    if (!Rcc_WaitValue(&RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_PLL)) {
        RCC->CFGR &= ~(RCC_CFGR_SW | cfgMask);   // back to HSI, no prescalers
        return false;
    }

    SystemCoreClockUpdate();

    return true;
}

void Rcc_EnableClocks(uint32_t ahb1, uint32_t apb1, uint32_t apb2)
{
    RCC->AHB1ENR |= ahb1;
    RCC->APB1ENR |= apb1;
    RCC->APB2ENR |= apb2;

    // STM32F4 errata: the peripheral clock becomes active 2 bus cycles
    // after the enable bit is set, so an access right after it can be lost.
    // Reading the register back is the documented workaround
    // (HAL does the same in every __HAL_RCC_xxx_CLK_ENABLE()).
    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;
    (void)RCC->APB2ENR;
}

void Rcc_ResetApb1(uint32_t mask)
{
    RCC->APB1RSTR |= mask;
    RCC->APB1RSTR &= ~mask;
}

uint32_t Rcc_GetPclk1Hz(void)
{
    uint32_t prescalerBits = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;

    return SystemCoreClock >> APBPrescTable[prescalerBits];
}

static uint8_t Rcc_GetPllpConfig(uint8_t divider)
{
    return divider / 2U - 1U;
}

static uint8_t Rcc_GetHpreConfig(uint32_t divider)
{
    ASSERT(Rcc_IsPowerOfTwo(divider));
    ASSERT(divider <= 512U && divider != 32U);

    if (divider == 1U) {
        return 0U;
    }

    uint8_t offset = divider >= 64U ? 6U : 7U;

    return offset + Rcc_Log2(divider);
}

static uint8_t Rcc_GetPpreConfig(uint32_t divider)
{
    ASSERT(Rcc_IsPowerOfTwo(divider));
    ASSERT(divider <= 16U);

    if (divider == 1U) {
        return 0U;
    }

    return 3U + Rcc_Log2(divider);
}

static bool Rcc_IsPowerOfTwo(uint32_t value)
{
    return value != 0U && (value & (value - 1U)) == 0U;
}

static uint8_t Rcc_Log2(uint32_t value)
{
    ASSERT(Rcc_IsPowerOfTwo(value));

    return 31U - __CLZ(value);
}

static bool Rcc_WaitValue(volatile const uint32_t *reg,
                         uint32_t mask,
                         uint32_t expectedValue)
{
    uint32_t count = 0;

    while (count < RCC_TIMEOUT_ITERATIONS) {
        uint32_t state = (*reg & mask);

        if (state == expectedValue) {
            return true;
        }

        count++;
    }

    return false;
}
