#ifndef WS2812_H
#define WS2812_H

#include <stdint.h>

#define WS2812_NUM_LEDS   8

void WS2812_Init(void);
void WS2812_SetPixel(uint8_t index, uint8_t r, uint8_t g, uint8_t b);
void WS2812_Fill(uint8_t r, uint8_t g, uint8_t b);
void WS2812_Clear(void);
void WS2812_Show(void);

#endif
