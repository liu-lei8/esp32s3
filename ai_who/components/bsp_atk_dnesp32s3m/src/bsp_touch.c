#include "bsp/touch.h"
#include "bsp/i2c.h"               // 你的 I2C BSP 头文件
#include "esp_log.h"
#include "esp_check.h"
#include "esp_lcd_touch_cst816s.h" // CST816T 驱动
#include "driver/i2c_master.h"
#include "bsp/xl9555.h"

static const char *TAG = "BSP_TOUCH";
static esp_lcd_touch_handle_t tp_handle = NULL;

esp_err_t bsp_touch_init(void)
{
    xl9555_pin_write_bsp(ATK_TOUCH_RST_IO, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    xl9555_pin_write_bsp(ATK_TOUCH_RST_IO, 1);
    vTaskDelay(pdMS_TO_TICKS(100));

    // 1. 获取 XL9555 已经初始化好的 I2C 总线句柄
    // 假设 bsp_i2c_init() 已经在 xl9555_init_bsp() 之前被调用过
    i2c_master_bus_handle_t bus_handle = bsp_i2c_get_handle();
    if (bus_handle == NULL) {
        ESP_LOGE(TAG, "I2C bus handle is NULL, please init I2C first!");
        return ESP_FAIL;
    }

    // 2. 在现有的 I2C 总线上，为 CST816T 创建 IO 设备
    esp_lcd_panel_io_handle_t tp_io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG();
    tp_io_config.scl_speed_hz = 100000; // 100K 速率

    ESP_RETURN_ON_ERROR(
        esp_lcd_new_panel_io_i2c(bus_handle, &tp_io_config, &tp_io_handle),
        TAG, "new touch io failed"
    );

    // 3. 配置触摸参数
    esp_lcd_touch_config_t tp_cfg = {
        .x_max = 280,
        .y_max = 240, // 你的屏幕分辨率
        .rst_gpio_num = BSP_TOUCH_RST,
        .int_gpio_num = BSP_TOUCH_INT,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 1,
            .mirror_x = 1,
            .mirror_y = 0,
        },
    };

    // 4. 创建 CST816T 触摸句柄
    ESP_RETURN_ON_ERROR(
        esp_lcd_touch_new_i2c_cst816s(tp_io_handle, &tp_cfg, &tp_handle),
        TAG, "new touch driver failed"
    );

    ESP_LOGI(TAG, "Touch CST816T initialized on shared I2C bus");
    return ESP_OK;
}

esp_lcd_touch_handle_t bsp_touch_get_handle(void)
{
    return tp_handle;
}