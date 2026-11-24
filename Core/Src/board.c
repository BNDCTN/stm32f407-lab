/*
 * board.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: srhii
 */

#include "board.h"
#include "stm32f407xx.h"

#define GPIO_AF_TIM4 2U

static void Board_InitClocks(void);
static void Board_InitGPIO(void);
static void Board_InitTimer(void);
static void Board_InitButton(void);
static void Board_InitSysTick(void);


void Board_Init(void) {
    Board_InitClocks();
    Board_InitGPIO();
    Board_InitTimer();
    Board_InitButton();
    Board_InitSysTick();
}


static void Board_InitClocks(void) {
    // GPIOA clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // GPIOD clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

    // TIM4 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    // SYSCFG clock
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
}


static void Board_InitTimer(void)
{
    // Prescaler
    TIM4->PSC = 15;

    // Auto-Reload Register
    TIM4->ARR = 999;

    // Initial brightness
    TIM4->CCR1 = 100; // PD12 - Green LED
    TIM4->CCR2 = 300; // PD13 - Orange LED

    // Channel 1: PWM mode 1
    TIM4->CCMR1 &= ~TIM_CCMR1_OC1M;
    TIM4->CCMR1 |= (6U << TIM_CCMR1_OC1M_Pos);
    TIM4->CCMR1 |= TIM_CCMR1_OC1PE;

    // Channel 2: PWM mode 1
    TIM4->CCMR1 &= ~TIM_CCMR1_OC2M;
    TIM4->CCMR1 |= (6U << TIM_CCMR1_OC2M_Pos);
    TIM4->CCMR1 |= TIM_CCMR1_OC2PE;

    // Enable output channels
    TIM4->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E;

    // Generate update event
    TIM4->EGR = TIM_EGR_UG;

    // Start timer
    TIM4->CR1 |= TIM_CR1_CEN;
}


static void Board_ConfigureAlternatePin(
    GPIO_TypeDef *gpio,
    uint8_t pin,
    uint8_t alternateFunction
) {
    uint32_t modeShift = pin * 2U;

    // Alternate Function mode
    gpio->MODER &= ~(3UL << modeShift);
    gpio->MODER |=  (2UL << modeShift);

    // Push-pull
    gpio->OTYPER &= ~(1UL << pin);

    // Low speed
    gpio->OSPEEDR &= ~(3UL << modeShift);

    // No pull-up / pull-down
    gpio->PUPDR &= ~(3UL << modeShift);

    // Alternate Function selection
    uint32_t afrIndex = pin / 8U;
    uint32_t afrShift = (pin % 8U) * 4U;

    gpio->AFR[afrIndex] &= ~(0xFUL << afrShift);
    gpio->AFR[afrIndex] |=
        (((uint32_t)alternateFunction & 0xFUL) << afrShift);
}


static void Board_InitGPIO(void)
{
    // PD12 -> TIM4_CH1 (green LED)
    Board_ConfigureAlternatePin(GPIOD, 12, GPIO_AF_TIM4);

    // PD13 -> TIM4_CH2 (orange LED)
    Board_ConfigureAlternatePin(GPIOD, 13, GPIO_AF_TIM4);
}


static void Board_InitButton(void)
{
    // PA0: Input mode (00)
    GPIOA->MODER &= ~(3UL << 0);

    // PA0: Pull-down (10)
    GPIOA->PUPDR &= ~(3UL << 0);
    GPIOA->PUPDR |=  (2UL << 0);

    // EXTI0 source: PA0
    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0;

    // Unmask EXTI0
    EXTI->IMR |= EXTI_IMR_MR0;

    // Rising-edge trigger
    EXTI->RTSR |= EXTI_RTSR_TR0;

    // Falling-edge trigger
    EXTI->FTSR |= EXTI_FTSR_TR0;

    // Clear any pending EXTI0 event
    EXTI->PR = EXTI_PR_PR0;

    // Enable EXTI0 interrupt in NVIC
    NVIC_SetPriority(EXTI0_IRQn, 5);
    NVIC_EnableIRQ(EXTI0_IRQn);
}

static void Board_InitSysTick(void)
{
    SysTick_Config(SystemCoreClock / 1000U);
}
