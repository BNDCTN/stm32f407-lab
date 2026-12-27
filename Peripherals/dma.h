/*
 * dma.h
 *
 * DMA transfers between memory and a peripheral register.
 * Knows nothing about timers, ADC, UART...: any of them can be the peripheral.
 *
 * Hides: CR layout, the "disable and wait" rule before reconfiguring,
 * irregular flag positions in LIFCR/HIFCR, and the start sequence.
 *
 * Contract:
 *   - The caller enables the DMA clock in RCC before using a stream.
 *   - Which stream + channel serves which request is fixed in hardware:
 *     RM0090, tables "DMA1 / DMA2 request mapping".
 *   - The caller also enables the request on the peripheral side (for
 *     example TIMx DIER.UDE), after the transfer is started here.
 *   - One request moves one item. The peripheral address is fixed, the
 *     memory address moves to the next item.
 *   - The buffer must stay alive while the transfer runs: static, not a
 *     local variable. It must not be in CCM RAM (DMA has no access to it).
 *   - Not supported: memory-to-memory, FIFO, bursts, double buffer, interrupts.
 */

#ifndef DMA_H_
#define DMA_H_

#include <stdint.h>
#include "stm32f407xx.h"

typedef enum {
    DMA_ITEM_8BIT  = 0U,    // values match the PSIZE/MSIZE encoding
    DMA_ITEM_16BIT = 1U,
    DMA_ITEM_32BIT = 2U
} DmaItemSize;

typedef enum {
    DMA_MODE_ONCE,          // stops after the last item
    DMA_MODE_CIRCULAR       // starts again from the first item, forever
} DmaMode;

typedef enum {
    DMA_STATUS_RUNNING,
    DMA_STATUS_DONE,        // all items were moved
    DMA_STATUS_ERROR        // the stream stopped on a bus error
} DmaStatus;

typedef struct {
    DMA_Stream_TypeDef *stream;
    uint8_t channel;        // 0..7
    DmaItemSize itemSize;   // same for memory and peripheral
    DmaMode mode;
} DmaConfig;

// Both functions (re)configure the stream from scratch: a transfer that is
// still running on it is stopped first.
// count: number of items (not bytes), 1..65535.
void Dma_StartToPeripheral(const DmaConfig *config, volatile void *peripheral,
                           const volatile void *source, uint16_t count);

void Dma_StartFromPeripheral(const DmaConfig *config, const volatile void *peripheral,
                             volatile void *destination, uint16_t count);

// State of the last transfer started on the stream. Only for DMA_MODE_ONCE.
// DONE is about the memory side: the peripheral may still be sending the last item
DmaStatus Dma_GetStatus(const DMA_Stream_TypeDef *stream);

// Returns when the stream is really off (the item in progress is finished)
void Dma_Stop(DMA_Stream_TypeDef *stream);

#endif /* DMA_H_ */
