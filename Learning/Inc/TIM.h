/*
 * TIM.h
 *
 *  Created on: 1 черв. 2026 р.
 *      Author: srhii
 */

#ifndef INC_TIM_H_
#define INC_TIM_H_

#define TIM2_BASE_ADDRESS   0x40000000UL
#define TIM3_BASE_ADDRESS   0x40000400UL
#define TIM4_BASE_ADDRESS   0x40000800UL
#define TIM5_BASE_ADDRESS   0x40000C00UL

typedef struct {
    volatile uint32_t CR1;     // 0x00  Control register 1
    volatile uint32_t CR2;     // 0x04  Control register 2
    volatile uint32_t SMCR;    // 0x08  Slave mode control register
    volatile uint32_t DIER;    // 0x0C  DMA/Interrupt enable register
    volatile uint32_t SR;      // 0x10  Status register
    volatile uint32_t EGR;     // 0x14  Event generation register
    volatile uint32_t CCMR1;   // 0x18  Capture/compare mode register 1
    volatile uint32_t CCMR2;   // 0x1C  Capture/compare mode register 2
    volatile uint32_t CCER;    // 0x20  Capture/compare enable register
    volatile uint32_t CNT;     // 0x24  Counter
    volatile uint32_t PSC;     // 0x28  Prescaler
    volatile uint32_t ARR;     // 0x2C  Auto-reload register
    uint32_t          RESERVED1; // 0x30  (reserved — TIM1/8 use RCR here, gp timers don't)
    volatile uint32_t CCR1;    // 0x34  Capture/compare register 1
    volatile uint32_t CCR2;    // 0x38  Capture/compare register 2
    volatile uint32_t CCR3;    // 0x3C  Capture/compare register 3
    volatile uint32_t CCR4;    // 0x40  Capture/compare register 4
    uint32_t          RESERVED2; // 0x44  (reserved — TIM1/8 use BDTR here)
    volatile uint32_t DCR;     // 0x48  DMA control register
    volatile uint32_t DMAR;    // 0x4C  DMA address for full transfer
    volatile uint32_t OR;      // 0x50  Option register
} GeneralTimerRegister;


#endif /* INC_TIM_H_ */
