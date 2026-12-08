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

SemaphoreHandle_t i2c_bus_mutex = NULL;     // 全局I2C互斥锁

// 1. 定义全局触摸数据
volatile uint16_t touch_x = 0;
volatile uint16_t touch_y = 0;
volatile bool touch_pressed = false;    // 用于官方的lvgl_port_touchpad_read函数获取坐标

// 独立的触摸读取任务
void touch_read_task(void *pvParameters)
{
    esp_lcd_touch_handle_t tp = bsp_touch_get_handle();
    esp_lcd_touch_point_data_t point_data[1];
    uint8_t touch_cnt = 0;
    uint8_t error_count = 0; // 错误计数器

    while (1) {
        if (xSemaphoreTake(i2c_bus_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            esp_err_t err = esp_lcd_touch_read_data(tp);
            if (err == ESP_OK) {
                err = esp_lcd_touch_get_data(tp, point_data, &touch_cnt, 1);
                if (err == ESP_OK && touch_cnt > 0) {
                    touch_x = point_data[0].x;
                    touch_y = point_data[0].y;
                    touch_pressed = true;
                } else {
                    touch_pressed = false;
                }
                error_count = 0; // 成功读取就清零
            } else {
                touch_pressed = false;
                error_count++;
                ESP_LOGW("TOUCH", "Read failed (%d times), resetting...", error_count);
                
                // 1. 复位 ESP32 内部 I2C 硬件
                i2c_master_bus_reset(bsp_i2c_get_handle());
                vTaskDelay(pdMS_TO_TICKS(10));

                // 2. 硬件强制复位 CST816T (拉低 RST)
                xl9555_pin_write_bsp(ATK_TOUCH_RST_IO, 0);
                vTaskDelay(pdMS_TO_TICKS(20));
                xl9555_pin_write_bsp(ATK_TOUCH_RST_IO, 1);
                
                // 3. 必须给足启动时间 (增加到 200ms)
                vTaskDelay(pdMS_TO_TICKS(200)); 
                
                // 4. 如果连续失败好几次都救不回来，说明驱动彻底挂了
                if (error_count > 5) {
                    ESP_LOGE("TOUCH", "Touch is dead, calling esp_restart()");
                    esp_restart(); // 如果是高可靠性产品，这时候重启是最安全的
                }
            }
            xSemaphoreGive(i2c_bus_mutex);
        }
        // 50Hz 的刷新率，加上一点延时让出 CPU
        vTaskDelay(pdMS_TO_TICKS(20)); 
    }
}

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