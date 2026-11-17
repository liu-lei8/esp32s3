#include "lvgl_port.h"
#include "bsp/display.h"    // 你的显示 BSP 头文件
#include "bsp/touch.h"      // 新的触摸头文件
#include "bsp/i2c.h"
#include "bsp/xl9555.h"
#include "esp_log.h"

static const char *TAG = "LVGL";

// LVGL显示权柄
static lv_disp_t *_lv_disp;
// LVGL触摸权柄
static lv_indev_t *_lv_indev = NULL;

lv_disp_rotation_t lvgl_disp_get_rotaion()
{
    return lv_disp_get_rotation(_lv_disp);
}

void lvgl_disp_set_rotaion(lv_disp_rotation_t rot)
{
    lv_disp_set_rotation(_lv_disp, rot);
}

/**
 * @brief 触摸接口
 *
 */
static void _display_indev_init()
{
    // 1. 初始化触摸 (内部会复用 XL9555 的 I2C 总线)
    ESP_ERROR_CHECK(bsp_touch_init());

    // 2. 获取触摸句柄并注册到 LVGL
    esp_lcd_touch_handle_t tp = bsp_touch_get_handle();
    const lvgl_port_touch_cfg_t touch_cfg = {
        .disp = _lv_disp,
        .handle = tp,
    };
    _lv_indev = lvgl_port_add_touch(&touch_cfg);
    ESP_LOGD(TAG, "display indev init");
}

/**
 * @brief 显示接口
 *
 */
static void _display_lcd_init()
{
    // 1.板载显示驱动初始化并获取对应句柄
    bsp_display_config_t cfg = {.max_transfer_sz = 240 * 40 * 2};
    esp_lcd_panel_handle_t panel_handler;
    esp_lcd_panel_io_handle_t io_handler;
    bsp_display_new(&cfg, &panel_handler, &io_handler);
    
    // 2.注册LVGL显示屏幕
    lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handler,
        .panel_handle = panel_handler,
        .buffer_size = (BSP_LCD_H_RES * (BSP_LCD_V_RES / 10)),
        .double_buffer = true, // 双缓冲区
        .hres = BSP_LCD_H_RES,
        .vres = BSP_LCD_V_RES,
        .monochrome = false, // 单色模式
        .rotation = {
            .swap_xy = true, // 横竖屏反转
            .mirror_x = true,
            .mirror_y = false,
        },
        .flags = {
            .swap_bytes = true, // RGB565 > BGR565
            .buff_dma = false,
            .buff_spiram = true,
        }};

    _lv_disp = lvgl_port_add_disp(&disp_cfg);
    ESP_LOGD(TAG, "display panel init");
}



void lvgl_disp_init(void)
{
    // 1.i2c和xl9555初始化
    ESP_ERROR_CHECK(bsp_i2c_init());
    ESP_ERROR_CHECK(xl9555_init_bsp());
    // 2.初始化 lvgl 接口
    lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl_port_init(&lvgl_cfg);  // 创建任务
    ESP_LOGI(TAG, "LVGL init start");
    // 3.将三大部分初始化
    bsp_display_backlight_on(); // 亮度初始化
    _display_lcd_init();        // 注册显示
    _display_indev_init();      // 注册触摸
    ESP_LOGI(TAG, "LVGL init success");
}

int32_t lvgl_disp_get_height()
{
    return lv_display_get_vertical_resolution(_lv_disp);
}

int32_t lvgl_disp_get_width()
{
    return lv_display_get_horizontal_resolution(_lv_disp);
}