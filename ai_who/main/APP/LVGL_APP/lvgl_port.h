#ifndef _LVGL_PORT_H_
#define _LVGL_PORT_H_

#include "esp_lvgl_port.h"
#include "lvgl.h"

void lvgl_disp_init();

lv_disp_rotation_t lvgl_disp_get_rotaion();

void lvgl_disp_set_rotaion(lv_disp_rotation_t rot);

int32_t lvgl_disp_get_height();

int32_t lvgl_disp_get_width();

#endif