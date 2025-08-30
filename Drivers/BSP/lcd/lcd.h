#ifndef __LCD_H_
#define __LCD_H_
#include "board_config.h"
#include "lcd_fonts.h"
#include "main.h"
#include <stdint.h>

#define LCD_WIDTH 800U
#define LCD_HEIGHT 480U
#define LCD_CLR_FMT LTDC_PIXEL_FORMAT_RGB565
#if LCD_CLR_FMT == LTDC_PIXEL_FORMAT_ARGB8888
#define LCD_PIXBYTES 4
#elif LCD_CLR_FMT == LTDC_PIXEL_FORMAT_RGB888
#define LCD_PIXBYTES 3
#else
#define LCD_PIXBYTES 2
#endif

extern struct _LCD lcd;
extern uint8_t     ltdc_gram[LCD_WIDTH * LCD_HEIGHT * LCD_PIXBYTES] __attribute__((section(".lcd_gram")));

struct _LCD
{
    uint8_t  pixbytes;
    uint16_t width;
    uint16_t height;
    uint8_t  dir;
    uint32_t gram_addr;
    uint32_t bg_clr;
    uint32_t color;
    uint32_t clr_fmt;
    pFONT*   Font;
};

#ifdef __cplusplus
extern "C"
{
#endif

    void Lcd_Initialize(uint16_t width, uint16_t height);
    void lcd_bg(uint8_t bg);
    void lcd_refresh(uint32_t clr);
    void lcd_draw_point(uint16_t x, uint16_t y, uint32_t clr);
    void LCD_DisplayChar(uint16_t x, uint16_t y, uint8_t c);
    void LCD_DisplayString(uint16_t x, uint16_t y, const char* p);
    void lcd_show_charCN(uint16_t x, uint16_t y, uint16_t cn_index);
    void lcd_fill_rect(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t clr);
    void lcd_fill_color(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint8_t* clr);

#ifdef __cplusplus
}
#endif
#endif
