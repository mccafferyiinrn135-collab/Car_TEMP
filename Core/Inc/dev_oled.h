#ifndef DEV_OLED_H
#define DEV_OLED_H

#include <stdbool.h>
#include <stdint.h>

bool OLED_Init(void);
bool OLED_IsReady(void);
void OLED_Clear(void);
void OLED_DrawString(uint8_t column, uint8_t page, const char *text);
void OLED_DrawStringScaled(uint8_t x, uint8_t y, const char *text, uint8_t scale);
void OLED_Update(void);

#endif
