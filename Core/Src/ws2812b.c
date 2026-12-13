#include "ws2812b.h"
#include "stm32f0xx.h"

/* Requires PCLK = 48 MHz -> SPI2 = 48 MHz / 8 = 6 MHz.
 * If your PCLK is different, change the BR bits in WS2812_Init()
 * so that the SPI clock is about 6 MHz. */

#define WS_BIT_0        0xC0u   /* 11000000 -> ~333 ns high */
#define WS_BIT_1        0xF8u   /* 11111000 -> ~833 ns high */
#define WS_RESET_BYTES  64u     /* ~85 us low = latch */

#define WS_DATA_BYTES   (WS2812_NUM_LEDS * 24u)

static uint8_t ws_buf[WS_DATA_BYTES + WS_RESET_BYTES];

void WS2812_Init(void)
{
    /* Clocks */
    RCC->AHBENR  |= RCC_AHBENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;

    /* PB15 -> alternate function, AF0 (SPI2_MOSI), very high speed */
    GPIOB->MODER   = (GPIOB->MODER & ~(3u << (15 * 2))) | (2u << (15 * 2));
    GPIOB->OSPEEDR |= (3u << (15 * 2));
    GPIOB->AFR[1]  &= ~(0xFu << ((15 - 8) * 4));        /* AF0 */

    /* SPI2: master, software NSS, fPCLK/8, CPOL=0, CPHA=0, MSB first */
    SPI2->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_BR_1;
    /* 8-bit frame, RXNE threshold at 8 bits */
    SPI2->CR2 = SPI_CR2_DS_0 | SPI_CR2_DS_1 | SPI_CR2_DS_2 | SPI_CR2_FRXTH;
    SPI2->CR1 |= SPI_CR1_SPE;

    WS2812_Clear();
    WS2812_Show();
}

void WS2812_SetPixel(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index >= WS2812_NUM_LEDS) return;

    uint32_t color = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;  /* WS2812B order: GRB */
    uint8_t *p = &ws_buf[index * 24u];

    for (int8_t bit = 23; bit >= 0; bit--) {
        *p++ = (color & (1u << bit)) ? WS_BIT_1 : WS_BIT_0;
    }
}

void WS2812_Fill(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 0; i < WS2812_NUM_LEDS; i++) {
        WS2812_SetPixel(i, r, g, b);
    }
    WS2812_Show();
}

void WS2812_Clear(void)
{
    WS2812_Fill(0, 0, 0);
    WS2812_Show();
}

void WS2812_Show(void)
{
    for (uint32_t i = 0; i < sizeof(ws_buf); i++) {
        while (!(SPI2->SR & SPI_SR_TXE)) { }
        *(volatile uint8_t *)&SPI2->DR = ws_buf[i];   /* 8-bit access is required */
    }
    while (SPI2->SR & SPI_SR_BSY) { }
}
