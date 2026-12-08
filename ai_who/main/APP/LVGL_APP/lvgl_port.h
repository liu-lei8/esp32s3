#ifndef _LVGL_PORT_H_
#define _LVGL_PORT_H_

#include "esp_lvgl_port.h"
#include "lvgl.h"

// 独立的触摸读取任务
void touch_read_task(void *pvParameters);

void lvgl_disp_init();

lv_disp_rotation_t lvgl_disp_get_rotaion();

void lvgl_disp_set_rotaion(lv_disp_rotation_t rot);

int32_t lvgl_disp_get_height();

int32_t lvgl_disp_get_width();

#endif