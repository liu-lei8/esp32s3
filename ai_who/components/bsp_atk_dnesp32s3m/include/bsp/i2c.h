#pragma once

#include "sdkconfig.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"


/* ========== I2C（XL9555和es8311 使用） ========== */
#define BSP_I2C_NUM     I2C_NUM_0
#define BSP_I2C_SCL     (GPIO_NUM_9)
#define BSP_I2C_SDA     (GPIO_NUM_8)

#define I2C0_FREQ       50000


/* ========== C++ 兼容包裹 ========== */
#ifdef __cplusplus
extern "C" {
#endif


/* ========== I2C 接口 ========== */
esp_err_t bsp_i2c_init(void);
esp_err_t bsp_i2c_deinit(void);
i2c_master_bus_handle_t bsp_i2c_get_handle(void);


#ifdef __cplusplus
}
#endif