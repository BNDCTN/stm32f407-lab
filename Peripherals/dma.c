/*
 * dma.c
 */

#include <stdbool.h>
#include <stddef.h>
#include "dma.h"
#include "fault.h"

#define DMA_STREAM_COUNT        8U
#define DMA_STREAM_STEP         (DMA1_Stream1_BASE - DMA1_Stream0_BASE)
#define DMA_CHANNEL_COUNT       8U
#define DMA_ALL_STREAM_FLAGS    0x3DUL  // TC, HT, TE, DME, FE (bit 1 is reserved)

typedef enum {
    DMA_DIRECTION_FROM_PERIPHERAL = 0U, // values match the DIR encoding
    DMA_DIRECTION_TO_PERIPHERAL   = 1U
} DmaDirection;

// Streams 0-3 are in the LISR/LIFCR registers, 4-7 in HISR/HIFCR; inside a register
// the four flag groups start at irregular bits
static const uint8_t flagGroupShift[4] = { 0U, 6U, 16U, 22U };

static void Dma_Start(const DmaConfig *config, DmaDirection direction,
                      uint32_t peripheralAddress, uint32_t memoryAddress, uint16_t count);
static DMA_TypeDef *Dma_GetController(const DMA_Stream_TypeDef *stream);
static uint32_t Dma_GetStreamIndex(const DMA_Stream_TypeDef *stream);
static void Dma_ClearFlags(const DMA_Stream_TypeDef *stream);
static bool Dma_IsInCcmRam(uint32_t address);

void Dma_StartToPeripheral(const DmaConfig *config, volatile void *peripheral,
                           const volatile void *source, uint16_t count)
{
    Dma_Start(config, DMA_DIRECTION_TO_PERIPHERAL,
              (uint32_t)peripheral, (uint32_t)source, count);
}

void Dma_StartFromPeripheral(const DmaConfig *config, const volatile void *peripheral,
                             volatile void *destination, uint16_t count)
{
    Dma_Start(config, DMA_DIRECTION_FROM_PERIPHERAL,
              (uint32_t)peripheral, (uint32_t)destination, count);
}

DmaStatus Dma_GetStatus(const DMA_Stream_TypeDef *stream)
{
    DMA_TypeDef *dma = Dma_GetController(stream);
    uint32_t index = Dma_GetStreamIndex(stream);

    uint32_t status = index < 4U ? dma->LISR : dma->HISR;
    uint32_t flags = status >> flagGroupShift[index % 4U];     // now as for stream 0

    // Only TE stops the stream. FE may appear in direct mode when the memory bus is
    // busy: the transfer goes on and nothing is lost
    if ((flags & DMA_LISR_TEIF0) != 0U) {
        return DMA_STATUS_ERROR;
    }

    if ((flags & DMA_LISR_TCIF0) != 0U) {
        return DMA_STATUS_DONE;
    }

    return DMA_STATUS_RUNNING;
}

void Dma_Stop(DMA_Stream_TypeDef *stream)
{
    (void)Dma_GetStreamIndex(stream);   // only validates the pointer

    stream->CR &= ~DMA_SxCR_EN;

    // EN reads 0 only after the item in progress is finished
    while ((stream->CR & DMA_SxCR_EN) != 0U) {
    }
}

static void Dma_Start(const DmaConfig *config, DmaDirection direction,
                      uint32_t peripheralAddress, uint32_t memoryAddress, uint16_t count)
{
    ASSERT(config != NULL);
    ASSERT(config->channel < DMA_CHANNEL_COUNT);
    ASSERT(config->itemSize <= DMA_ITEM_32BIT);
    ASSERT(config->mode == DMA_MODE_ONCE || config->mode == DMA_MODE_CIRCULAR);
    ASSERT(peripheralAddress != 0U && memoryAddress != 0U);
    ASSERT(count > 0U);

    // Both addresses must be aligned to the item size
    uint32_t itemBytes = 1UL << (uint32_t)config->itemSize;
    ASSERT(peripheralAddress % itemBytes == 0U);
    ASSERT(memoryAddress % itemBytes == 0U);
    ASSERT(!Dma_IsInCcmRam(memoryAddress));

    DMA_Stream_TypeDef *stream = config->stream;

    // Stream registers are write-protected while EN = 1
    Dma_Stop(stream);

    // A flag left from the previous transfer prevents the stream from starting
    Dma_ClearFlags(stream);

    stream->PAR = peripheralAddress;
    stream->M0AR = memoryAddress;
    stream->NDTR = count;

    // Direct mode (no FIFO): memory item size always follows PSIZE
    stream->FCR &= ~(DMA_SxFCR_DMDIS | DMA_SxFCR_FEIE);

    // Plain "=" on purpose: every field not listed here becomes 0, so nothing
    // is inherited from the previous user of the stream
    uint32_t cr = ((uint32_t)config->channel << DMA_SxCR_CHSEL_Pos)
                | ((uint32_t)config->itemSize << DMA_SxCR_MSIZE_Pos)
                | ((uint32_t)config->itemSize << DMA_SxCR_PSIZE_Pos)
                | ((uint32_t)direction << DMA_SxCR_DIR_Pos)
                | DMA_SxCR_MINC;

    if (config->mode == DMA_MODE_CIRCULAR) {
        cr |= DMA_SxCR_CIRC;
    }

    stream->CR = cr;

    __DMB();    // CPU writes to the buffer are finished before DMA reads it
    stream->CR = cr | DMA_SxCR_EN;
}

// Both controllers have the same layout, so the stream address alone
// tells its controller and index
static DMA_TypeDef *Dma_GetController(const DMA_Stream_TypeDef *stream)
{
    return ((uintptr_t)stream >= DMA2_BASE) ? DMA2 : DMA1;
}

static uint32_t Dma_GetStreamIndex(const DMA_Stream_TypeDef *stream)
{
    uintptr_t firstStream = (Dma_GetController(stream) == DMA2) ? DMA2_Stream0_BASE
                                                                : DMA1_Stream0_BASE;
    uintptr_t address = (uintptr_t)stream;

    ASSERT(address >= firstStream);
    ASSERT((address - firstStream) % DMA_STREAM_STEP == 0U);

    uint32_t index = (uint32_t)((address - firstStream) / DMA_STREAM_STEP);
    ASSERT(index < DMA_STREAM_COUNT);

    return index;
}

static void Dma_ClearFlags(const DMA_Stream_TypeDef *stream)
{
    DMA_TypeDef *dma = Dma_GetController(stream);
    uint32_t index = Dma_GetStreamIndex(stream);
    uint32_t flags = DMA_ALL_STREAM_FLAGS << flagGroupShift[index % 4U];

    if (index < 4U) {
        dma->LIFCR = flags;     // write 1 to clear, zeros have no effect
    } else {
        dma->HIFCR = flags;
    }
}

static bool Dma_IsInCcmRam(uint32_t address)
{
    return address >= CCMDATARAM_BASE && address <= CCMDATARAM_END;
}
