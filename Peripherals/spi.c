/*
 * spi.c
 */

#include <stddef.h>
#include "spi.h"
#include "rcc.h"
#include "tick.h"
#include "fault.h"

#define SPI_TIMEOUT_MS 10U

static uint8_t Spi_GetBaudRate(uint32_t pclkHz, uint32_t maxHz);
static bool Spi_WaitFlag(SPI_TypeDef *spi, uint32_t flag, bool expectedState);
static bool Spi_WaitFlagUntil(SPI_TypeDef *spi, uint32_t flag, bool expectedState,
                              uint32_t start, uint32_t timeoutMs);

void Spi_Init(SPI_TypeDef *spi, SpiMode mode, uint32_t maxHz)
{
    ASSERT(spi == SPI2 || spi == SPI3);

    uint32_t pclkHz = Rcc_GetPclk1Hz();
    uint8_t baudRate = Spi_GetBaudRate(pclkHz, maxHz);

    ASSERT(baudRate < 8U);

    spi->CR1 = ((uint32_t)mode << SPI_CR1_CPHA_Pos)
        | ((uint32_t)baudRate << SPI_CR1_BR_Pos)
        | SPI_CR1_MSTR
        | SPI_CR1_SSM
        | SPI_CR1_SSI
        | SPI_CR1_BIDIMODE
        | SPI_CR1_BIDIOE;

    spi->CR1 |= SPI_CR1_SPE;
}

bool Spi_Write(SPI_TypeDef *spi, const uint8_t *data, uint32_t size)
{
    ASSERT(__get_IPSR() == 0U);

    for (uint32_t i = 0; i < size; i++) {
        if (!Spi_WaitFlag(spi, SPI_SR_TXE, true)) {
            return false;
        }

        spi->DR = data[i];
    }

    return Spi_WaitFlag(spi, SPI_SR_TXE, true)
        && Spi_WaitFlag(spi, SPI_SR_BSY, false);
}

void Spi_StartWriteDma(SPI_TypeDef *spi, const DmaConfig *dma,
                       const uint8_t *data, uint16_t size)
{
    ASSERT(spi == SPI2 || spi == SPI3);
    ASSERT(dma != NULL);
    ASSERT(data != NULL);
    ASSERT(size > 0U);

    ASSERT(dma->itemSize == DMA_ITEM_8BIT);
    ASSERT(dma->mode == DMA_MODE_ONCE);

    ASSERT(!(spi->CR2 & SPI_CR2_TXDMAEN));

    Dma_StartToPeripheral(dma, &spi->DR, data, size);

    spi->CR2 |= SPI_CR2_TXDMAEN;
}

bool Spi_FinishWriteDma(SPI_TypeDef *spi, const DmaConfig *dma, uint32_t timeoutMs)
{
    ASSERT(spi == SPI2 || spi == SPI3);
    ASSERT(dma != NULL);
    ASSERT(__get_IPSR() == 0U);
    ASSERT(spi->CR2 & SPI_CR2_TXDMAEN);

    bool success = false;
    uint32_t start = Tick_GetMs();

    while (Tick_GetMs() - start < timeoutMs) {
        DmaStatus dmaStatus = Dma_GetStatus(dma->stream);

        if (dmaStatus == DMA_STATUS_ERROR) {
            break;
        }

        if (dmaStatus == DMA_STATUS_DONE) {
            success = Spi_WaitFlagUntil(
                        spi, SPI_SR_TXE, true, start, timeoutMs)
                   && Spi_WaitFlagUntil(
                        spi, SPI_SR_BSY, false, start, timeoutMs);
            break;
        }
    }

    Dma_Stop(dma->stream);
    spi->CR2 &= ~SPI_CR2_TXDMAEN;

    return success;
}

static uint8_t Spi_GetBaudRate(uint32_t pclkHz, uint32_t maxHz)
{
    uint8_t i = 0;

    for (; i < 8U; i++) {
        uint32_t divider = 2U << i;

        if ((uint64_t)maxHz * divider >= pclkHz) {
            break;
        }
    }

    return i;
}

static bool Spi_WaitFlag(SPI_TypeDef *spi, uint32_t flag, bool expectedState)
{
    if (((spi->SR & flag) != 0U) == expectedState) {
        return true;
    }

    uint32_t start = Tick_GetMs();

    while (((spi->SR & flag) != 0U) != expectedState) {
        if (Tick_GetMs() - start >= SPI_TIMEOUT_MS) {
            return false;
        }
    }

    return true;
}

static bool Spi_WaitFlagUntil(SPI_TypeDef *spi, uint32_t flag, bool expectedState,
                              uint32_t start, uint32_t timeoutMs)
{
    while (((spi->SR & flag) != 0U) != expectedState) {
        if (Tick_GetMs() - start >= timeoutMs) {
            return false;
        }
    }

    return true;
}
