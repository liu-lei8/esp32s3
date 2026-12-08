#pragma once
#include "esp_lcd_types.h"
#include "esp_err.h"

/*常用颜色值*/
#define WHITE               0xFFFF/*白色*/
#define BLACK               0x0000/*黑色*/
#define RED                 0xF800/*红色*/
#define GREEN               0x07E0/*绿色*/
#define BLUE                0x001F/*蓝色*/
#define MAGENTA             0XF81F/*品红色/紫红色= BLUE + RED */
#define YELLOW              0XFFE0/*黄色= GREEN + RED */
#define CYAN                0X07FF/*青色= GREEN + BLUE */
/*非常用颜色*/
#define BROWN               0XBC40/*棕色*/
#define BRRED               0XFC07/*棕红色*/
#define GRAY                0X8430/*灰色*/
#define DARKBLUE            0X01CF/*深蓝色*/
#define LIGHTBLUE           0X7D7C/*浅蓝色*/
#define GRAYBLUE            0X5458/*灰蓝色*/
#define LIGHTGREEN          0X841F/*浅绿色*/
#define LGRAY               0XC618/*浅灰色(PANNEL),窗体背景色*/
#define LGRAYBLUE           0XA651/*浅灰蓝色(中间层颜色) */
#define LBBLUE              0X2B12/*浅棕蓝色(选择条目的反色) */

/* ========== LCD (ST7789V, SPI) ========== */
#define BSP_LCD_SPI_NUM            (SPI2_HOST)
#define BSP_LCD_PIXEL_CLOCK_HZ     (20 * 1000 * 1000)
#define BSP_LCD_MOSI               (GPIO_NUM_11)
#define BSP_LCD_CLK                (GPIO_NUM_12)
#define BSP_LCD_MISO               (GPIO_NUM_13)
#define BSP_LCD_DC                 (GPIO_NUM_40)   // 对应你代码里的 LCD_NUM_WR
#define BSP_LCD_CS                 (GPIO_NUM_21)
// RST 和背光通过 XL9555 控制，不是 GPIO
#define BSP_LCD_RST                (GPIO_NUM_NC)
#define BSP_LCD_BACKLIGHT          (GPIO_NUM_NC)

#define ESP_LCD_COLOR_FORMAT_RGB565    (1)
#define ESP_LCD_COLOR_FORMAT_RGB888    (2)

#define BSP_LCD_COLOR_FORMAT        (ESP_LCD_COLOR_FORMAT_RGB565)
#define BSP_LCD_BIGENDIAN           (1)
#define BSP_LCD_BITS_PER_PIXEL      (16)
#define BSP_LCD_COLOR_SPACE         (LCD_RGB_ELEMENT_ORDER_RGB)
#define BSP_LCD_H_RES              (280)
#define BSP_LCD_V_RES              (240)

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int max_transfer_sz;
} bsp_display_config_t;

typedef struct {
    esp_lcd_panel_io_handle_t   io;
    esp_lcd_panel_handle_t      panel;
    esp_lcd_panel_handle_t      control;
} bsp_lcd_handles_t;

esp_err_t bsp_display_new(const bsp_display_config_t *config, esp_lcd_panel_handle_t *ret_panel,
                          esp_lcd_panel_io_handle_t *ret_io);
esp_err_t bsp_display_new_with_handles(const bsp_display_config_t *config, bsp_lcd_handles_t *ret_handles); // 内部已经初始化了SPI2总线
bsp_lcd_handles_t bsp_display_get_handle(void);
void bsp_display_delete(void);
esp_err_t bsp_display_brightness_init(void);
esp_err_t bsp_display_brightness_deinit(void);
esp_err_t bsp_display_brightness_set(int brightness_percent);
esp_err_t bsp_display_backlight_on(void);
esp_err_t bsp_display_backlight_off(void);

// 新增：无论是否使用 LVGL 都需要提供这两个函数
bool bsp_display_lock(uint32_t timeout_ms);
void bsp_display_unlock(void);

void bsp_display_clean(void);
void bsp_display_show_char(uint16_t x, uint16_t y, uint8_t chr, uint16_t fc, uint16_t bc, uint8_t sizey, uint8_t mode);
void bsp_display_show_string(uint16_t x, uint16_t y, const char* string, uint16_t fc, uint16_t bc, uint8_t sizey, uint8_t mode);
/**
 * @brief 在摄像头帧上打印格式化字符串
 * @param frame   帧缓冲区首地址 (例如 fb->buf)
 * @param width   帧宽度 (例如 240)
 * @param height  帧高度 (例如 240)
 * @param x       起始 X 坐标
 * @param y       起始 Y 坐标
 * @param color   字体颜色 (RGB565,内部已经进行了大端序的翻转)
 * @param sizey   字体大小 (12 16 24 32)
 * @param format  格式化字符串，例如 "ID: %d"
 * @param ...     可变参数
 */
void frame_printf(uint16_t *frame, int width, int height, int x, int y, uint16_t color, uint8_t sizey, const char *format, ...);

#ifdef __cplusplus
}
#endif