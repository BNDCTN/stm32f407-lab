/*
 * spi.h
 *
 * SPI master, transmit only: blocking or by DMA.
 * Knows nothing about displays: it only moves bytes. Chip select and other
 * control pins belong to the caller.
 *
 * Hides: the clock divider, the CPOL/CPHA bits, software NSS, the end of
 * a transfer and timeouts.
 *
 * Contract:
 *   - SPI2 and SPI3 only (ASSERT): SPI1 is on APB2.
 *   - The caller enables the SPI clock in RCC before Spi_Init().
 *   - Frames are 8 bits, most significant bit first.
 *   - Timeouts use the system tick: call Tick_Init() first, and do not write
 *     from an interrupt (ASSERT).
 *   - Not supported: receiving, 16-bit frames.
 */

#ifndef SPI_H_
#define SPI_H_

#include <stdbool.h>
#include <stdint.h>
#include "dma.h"
#include "stm32f407xx.h"

// Bit 1 is CPOL (idle level of SCK), bit 0 is CPHA (0 - sampled on the first edge)
typedef enum {
    SPI_MODE_0 = 0U,
    SPI_MODE_1 = 1U,
    SPI_MODE_2 = 2U,
    SPI_MODE_3 = 3U
} SpiMode;

// maxHz: the highest SCK frequency the device allows. The real one is the nearest
// PCLK1 / 2^n (n = 1..8) that is not above it. ASSERT if even PCLK1 / 256 is too fast
void Spi_Init(SPI_TypeDef *spi, SpiMode mode, uint32_t maxHz);

// Returns when the last bit has left the pins, so the caller may release chip select.
// Returns false only if the peripheral is stuck: SPI has no acknowledge, so a missing
// device is not noticed.
bool Spi_Write(SPI_TypeDef *spi, const uint8_t *data, uint32_t size);

// The same transfer by DMA, in two steps: the CPU is free between them.
//   - The caller enables the DMA clock. dma: the stream and channel that serve the TX
//     request of this SPI, DMA_ITEM_8BIT, DMA_MODE_ONCE.
//   - data must stay alive and unchanged until Spi_FinishWriteDma() returns.
//   - Every start needs a finish before the next transfer of any kind.
void Spi_StartWriteDma(SPI_TypeDef *spi, const DmaConfig *dma,
                       const uint8_t *data, uint16_t size);

// Returns when the last bit has left the pins, like Spi_Write(). The stream and the DMA
// request are off after it, also on failure.
// Returns false on a DMA error or if the transfer did not end within timeoutMs
bool Spi_FinishWriteDma(SPI_TypeDef *spi, const DmaConfig *dma, uint32_t timeoutMs);

#endif /* SPI_H_ */
