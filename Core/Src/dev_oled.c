#include "dev_oled.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "app_config.h"
#include "bsp_i2c.h"

typedef struct {
    char ch;
    uint8_t data[5];
} OledGlyph;

static bool s_ready;
static uint8_t s_buffer[APP_OLED_WIDTH * APP_OLED_HEIGHT / 8U];

static const OledGlyph s_font[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
    {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
    {'.', {0x00, 0x60, 0x60, 0x00, 0x00}},
    {'/', {0x20, 0x10, 0x08, 0x04, 0x02}},
    {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
    {'?', {0x02, 0x01, 0x51, 0x09, 0x06}},
    {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
    {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
    {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
    {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
    {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
    {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
    {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
    {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
    {'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}},
    {'B', {0x7F, 0x49, 0x49, 0x49, 0x36}},
    {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
    {'D', {0x7F, 0x41, 0x41, 0x22, 0x1C}},
    {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
    {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}},
    {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}},
    {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
    {'J', {0x20, 0x40, 0x41, 0x3F, 0x01}},
    {'K', {0x7F, 0x08, 0x14, 0x22, 0x41}},
    {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
    {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
    {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
    {'Q', {0x3E, 0x41, 0x51, 0x21, 0x5E}},
    {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
    {'S', {0x46, 0x49, 0x49, 0x49, 0x31}},
    {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
    {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
    {'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
    {'W', {0x7F, 0x20, 0x18, 0x20, 0x7F}},
    {'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
    {'Y', {0x03, 0x04, 0x78, 0x04, 0x03}},
    {'Z', {0x61, 0x51, 0x49, 0x45, 0x43}},
};

static const uint8_t *oled_find_glyph(char ch)
{
    size_t idx;
    char lookup = (char)toupper((unsigned char)ch);

    for (idx = 0U; idx < (sizeof(s_font) / sizeof(s_font[0])); idx++) {
        if (s_font[idx].ch == lookup) {
            return s_font[idx].data;
        }
    }

    return s_font[5].data;
}

static const uint8_t *oled_get_init_sequence(size_t *size)
{
#if APP_OLED_CONTROLLER == APP_OLED_CONTROLLER_SH1106
    static const uint8_t init_seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0xAD, 0x8B, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x80,
        0xD9, 0x22, 0xDB, 0x40, 0xA4, 0xA6, 0xAF,
    };
#else
    static const uint8_t init_seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6,
        0x2E, 0xAF,
    };
#endif

    if (size != NULL) {
        *size = sizeof(init_seq);
    }

    return init_seq;
}

static HAL_StatusTypeDef oled_write_command(uint8_t command)
{
    uint8_t payload[2];
    HAL_StatusTypeDef status;

    payload[0] = 0x00U;
    payload[1] = command;
    status = BSP_I2C_Transmit(APP_OLED_I2C_ADDR, payload, sizeof(payload));
    if (status != HAL_OK) {
        s_ready = false;
    }

    return status;
}

static HAL_StatusTypeDef oled_write_data(const uint8_t *data, uint8_t size)
{
    uint8_t payload[17];
    HAL_StatusTypeDef status;

    if ((data == NULL) || (size == 0U) || (size > 16U)) {
        return HAL_ERROR;
    }

    payload[0] = 0x40U;
    memcpy(&payload[1], data, size);
    status = BSP_I2C_Transmit(APP_OLED_I2C_ADDR, payload, (uint16_t)(size + 1U));
    if (status != HAL_OK) {
        s_ready = false;
    }

    return status;
}

static void oled_set_pixel(uint8_t x, uint8_t y, bool on)
{
    uint16_t index;
    uint8_t bit_mask;

    if ((x >= APP_OLED_WIDTH) || (y >= APP_OLED_HEIGHT)) {
        return;
    }

    index = (uint16_t)((y / 8U) * APP_OLED_WIDTH + x);
    bit_mask = (uint8_t)(1U << (y % 8U));

    if (on) {
        s_buffer[index] |= bit_mask;
    } else {
        s_buffer[index] &= (uint8_t)(~bit_mask);
    }
}

static void oled_draw_char(uint8_t column, uint8_t page, char ch)
{
    const uint8_t *glyph;
    uint16_t base;
    uint8_t idx;

    if ((page >= (APP_OLED_HEIGHT / 8U)) || (column >= APP_OLED_WIDTH)) {
        return;
    }

    glyph = oled_find_glyph(ch);
    base = (uint16_t)(page * APP_OLED_WIDTH + column);

    for (idx = 0U; (idx < 5U) && ((column + idx) < APP_OLED_WIDTH); idx++) {
        s_buffer[base + idx] = glyph[idx];
    }

    if ((column + 5U) < APP_OLED_WIDTH) {
        s_buffer[base + 5U] = 0x00U;
    }
}

static void oled_draw_char_scaled(uint8_t x, uint8_t y, char ch, uint8_t scale)
{
    const uint8_t *glyph;
    uint8_t col;
    uint8_t row;
    uint8_t dx;
    uint8_t dy;

    if (scale == 0U) {
        return;
    }

    glyph = oled_find_glyph(ch);

    for (col = 0U; col < 5U; col++) {
        for (row = 0U; row < 8U; row++) {
            if ((glyph[col] & (uint8_t)(1U << row)) == 0U) {
                continue;
            }

            for (dx = 0U; dx < scale; dx++) {
                for (dy = 0U; dy < scale; dy++) {
                    oled_set_pixel((uint8_t)(x + (col * scale) + dx),
                                   (uint8_t)(y + (row * scale) + dy),
                                   true);
                }
            }
        }
    }
}

bool OLED_Init(void)
{
    size_t idx;
    size_t init_seq_size;
    const uint8_t *init_seq;

    s_ready = false;
    init_seq = oled_get_init_sequence(&init_seq_size);
    s_ready = BSP_I2C_IsReady(APP_OLED_I2C_ADDR);
    if (!s_ready) {
        return false;
    }

    for (idx = 0U; idx < init_seq_size; idx++) {
        if (oled_write_command(init_seq[idx]) != HAL_OK) {
            s_ready = false;
            return false;
        }
    }

    OLED_Clear();
    OLED_Update();
    return s_ready;
}

bool OLED_IsReady(void)
{
    return s_ready;
}

void OLED_Clear(void)
{
    memset(s_buffer, 0, sizeof(s_buffer));
}

void OLED_DrawString(uint8_t column, uint8_t page, const char *text)
{
    uint8_t cursor = column;

    if (text == NULL) {
        return;
    }

    while ((*text != '\0') && (cursor < APP_OLED_WIDTH)) {
        oled_draw_char(cursor, page, *text);
        cursor = (uint8_t)(cursor + 6U);
        text++;
    }
}

void OLED_DrawStringScaled(uint8_t x, uint8_t y, const char *text, uint8_t scale)
{
    uint8_t cursor = x;

    if ((text == NULL) || (scale == 0U)) {
        return;
    }

    while ((*text != '\0') && (cursor < APP_OLED_WIDTH)) {
        oled_draw_char_scaled(cursor, y, *text, scale);
        cursor = (uint8_t)(cursor + (6U * scale));
        text++;
    }
}

void OLED_Update(void)
{
    uint8_t page;
    uint8_t offset;

    if (!s_ready) {
        return;
    }

    for (page = 0U; page < (APP_OLED_HEIGHT / 8U); page++) {
        if (oled_write_command((uint8_t)(0xB0U | page)) != HAL_OK) {
            return;
        }
        if (oled_write_command((uint8_t)(APP_OLED_COLUMN_OFFSET & 0x0FU)) != HAL_OK) {
            return;
        }
        if (oled_write_command((uint8_t)(0x10U | ((APP_OLED_COLUMN_OFFSET >> 4U) & 0x0FU))) != HAL_OK) {
            return;
        }

        for (offset = 0U; offset < APP_OLED_WIDTH; offset = (uint8_t)(offset + 16U)) {
            if (oled_write_data(&s_buffer[(page * APP_OLED_WIDTH) + offset], 16U) != HAL_OK) {
                return;
            }
        }
    }
}
