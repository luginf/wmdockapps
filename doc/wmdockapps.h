#ifndef WM_DOCKAPPS_DOCKAPPS_H
#define WM_DOCKAPPS_DOCKAPPS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

//
// initialization
//

typedef struct WDConfig {
    const char*  name;
    unsigned int size;
    unsigned int inset;
} WDConfig;

bool wd_init(int argc, char* argv[], WDConfig const* cfg, char* err_buf, size_t err_buf_sz);
void wd_finalize(void);

//
// events
//

typedef enum { WDE_EXPOSE } WDEventType;

typedef struct WDEvent {
    WDEventType type;
} WDEvent;

bool wd_sleep(size_t ms);
bool wd_poll_event(WDEvent const* e);

//
// drawing
//

typedef struct { uint8_t r, g, b; } WDColor;

#define WDC_LCD_BRIGHT (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfe }
#define WDC_LCD_ON     (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfd }
#define WDC_LCD_HALF   (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfc }
#define WDC_LCD_OFF    (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfb }
#define WDC_LCD_BG     (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfa }

void wd_draw_line(size_t x1, size_t y1, size_t x2, size_t y2, WDColor color);

void wd_flush(void);

/*

// initialization and events

typedef struct { uint8_t r, g, b; } WDColor;

typedef struct {
    unsigned int size;
} WDOptions;

typedef enum { WD_LEFT, WD_RIGHT, WD_MIDDLE, WD_WHEEL_UP, WD_WHEEL_DOWN } WDMouseButton;

typedef struct {
    const char* name;

    void (*init)(int argc, char* argv, WDOptions* opt);
    void (*destroy)(void);
    void (*print_options)(FILE* f);
    void (*on_click)(size_t x, size_t y, WDMouseButton button);
    void (*draw)(void);
} WMDockAppsDef;

void wd_run(WMDockAppsDef* def, int argc, char* argv[]);

// text

typedef struct WDFont WDFont;
extern WDFont* wd_font_small;
extern WDFont* wd_font_lcd_medium;
extern WDFont* wd_font_lcd_large;

WDFont const* wd_create_font(const char* xpm, size_t char_w, size_t char_h, size_t chars_per_line);
void          wd_destroy_font(WDFont const* font);

void wd_text(size_t x, size_t y, WDFont const* font, WDColor color, char* fmt, ...);

// images

typedef struct WDImage WDImage;
WDImage const* wd_load_image_xpm(const char* xpm, WDColor* transparent_color);
void           wd_destroy_image(WDImage const* image);

// controls

typedef struct WDControl WDControl;
typedef struct WDControlType WDControlType;

typedef struct {
    size_t w, h;
    void (*draw)(struct WDControl*);
    void (*on_click)(struct WDControl*, size_t x, size_t y, WDMouseButton button);
    void* data;
} WDControlDef;

WDControlType const* wd_create_control_type(WDControlDef* def);
void                 wd_destroy_control_type(WDControlType const* type);

extern WDControlType const* wd_control_panel_button;

// drawing

#define WDC_LCD_BRIGHT (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfe }
#define WDC_LCD_ON     (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfd }
#define WDC_LCD_HALF   (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfc }
#define WDC_LCD_OFF    (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfb }
#define WDC_LCD_BG     (WDColor) { .r = 0xff, .g = 0xff, .b = 0xfa }

void wd_draw_point(size_t x, size_t y, WDColor color);
void wd_draw_line(size_t x1, size_t y1, size_t x2, size_t y2, WDColor color);
void wd_draw_rectangle(size_t x1, size_t y1, size_t x2, size_t y2, WDColor color, bool filled);
void wd_draw_image(WDImage* image, size_t x, size_t y, size_t w, size_t h);
void wd_draw_control(WDControl* control, size_t x, size_t y);
 */

#endif //WM_DOCKAPPS_DOCKAPPS_H
