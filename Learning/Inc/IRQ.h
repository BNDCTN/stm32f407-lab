/*
 * IRQ.h
 *
 *  Created on: 26 трав. 2026 р.
 *      Author: srhii
 */

#ifndef INC_IRQ_H_
#define INC_IRQ_H_

#define SYSCFG_ADDRESS 0x40013800
#define EXTI_ADDRESS 0x40013C00

typedef struct {
	uint32_t MEMRMP;
	uint32_t PMC;
	uint32_t EXTICR1;
	uint32_t EXTICR2;
	uint32_t EXTICR3;
	uint32_t EXTICR4;
	uint32_t CMPCR;
} SysCfg;

typedef struct {
	uint32_t IMR;
	uint32_t EMR;
	uint32_t RTSR;
	uint32_t FTSR;
	uint32_t SWIER;
	uint32_t PR;
} Exti;


#endif /* INC_IRQ_H_ */
