#pragma once

#include "esp_err.h"
#include "esp_lcd_touch_cst816s.h"
#include "driver/gpio.h"

// 触摸的中断和复位引脚
// INT 和 RST 由 XL9555 控制 (ATK_TOUCH_INT_IO / ATK_TOUCH_RST_IO)
// 如果它们直接连接到 ESP32 的 GPIO，请修改为实际引脚号；否则保持 GPIO_NUM_NC。
#define BSP_TOUCH_INT        (GPIO_NUM_NC)  // 若由 XL9555 控制，此处必须为 NC
#define BSP_TOUCH_RST        (GPIO_NUM_NC)  // 若由 XL9555 控制，此处必须为 NC

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t bsp_touch_init(void);
esp_lcd_touch_handle_t bsp_touch_get_handle(void);

#ifdef __cplusplus
}
#endif